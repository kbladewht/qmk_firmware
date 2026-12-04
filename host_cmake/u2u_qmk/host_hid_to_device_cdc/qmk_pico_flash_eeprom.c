#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "hardware/flash.h"
#include "hardware/regs/addressmap.h"
#include "pico/error.h"
#include "pico/flash.h"
#include "pico/platform.h"
#include "pico/time.h"

#define EEPROM_DATA_SIZE 20480u
#define PICO_FLASH_TOTAL_SIZE_BYTES (4u * 1024u * 1024u)
#define FLASH_STORAGE_SIZE (256u * 1024u)
#define FLASH_SLOT_SECTORS 6u
#define FLASH_SLOT_SIZE (FLASH_SECTOR_SIZE * FLASH_SLOT_SECTORS)
#define FLASH_SLOT_COUNT (FLASH_STORAGE_SIZE / FLASH_SLOT_SIZE)
#define FLASH_STORAGE_MAGIC 0x564D4B51u
#define FLASH_STORAGE_VERSION 1u
#define FLASH_WRITE_DELAY_US 500000u
#define FLASH_OPERATION_INTERVAL_US 2000u
#define FLASH_RETRY_DELAY_US 2000000u
#define FLASH_OPERATION_TIMEOUT_MS 1000u

void qmk_pico_host_flash_request_pause(void);
bool qmk_pico_host_flash_is_paused(void);
void qmk_pico_host_flash_request_resume(void);
bool qmk_pico_host_flash_is_running(void);

#define FLASH_RECORD_RAW_SIZE (sizeof(flash_record_header_t) + EEPROM_DATA_SIZE)
#define FLASH_RECORD_PROGRAM_SIZE \
  (((FLASH_RECORD_RAW_SIZE + FLASH_PAGE_SIZE - 1u) / FLASH_PAGE_SIZE) * FLASH_PAGE_SIZE)

typedef struct __attribute__((packed)) {
  uint32_t magic;
  uint32_t generation;
  uint16_t data_size;
  uint16_t version;
  uint32_t crc32;
} flash_record_header_t;

typedef enum {
  FLASH_OPERATION_ERASE,
  FLASH_OPERATION_PROGRAM,
} flash_operation_type_t;

typedef struct {
  flash_operation_type_t type;
  uint32_t offset;
  const uint8_t *data;
} flash_operation_t;

_Static_assert(sizeof(flash_record_header_t) == 16, "Unexpected flash record header size");
_Static_assert(FLASH_STORAGE_SIZE % FLASH_SECTOR_SIZE == 0, "Flash storage must be sector-aligned");
_Static_assert(FLASH_RECORD_PROGRAM_SIZE <= FLASH_SLOT_SIZE, "EEPROM snapshot does not fit in a flash slot");
_Static_assert(FLASH_SLOT_COUNT > 1, "Flash storage must contain multiple snapshot slots");

#if !defined(PICO_FLASH_SIZE_BYTES)
#    error PICO_FLASH_SIZE_BYTES must describe the physical flash capacity
#endif

#if !defined(PICO_FLASH_APP_SIZE_BYTES)
#    error PICO_FLASH_APP_SIZE_BYTES must match the linker flash region
#endif

#if PICO_FLASH_SIZE_BYTES < PICO_FLASH_TOTAL_SIZE_BYTES
#    error Physical flash is smaller than the configured RP2350 flash capacity
#endif

#if PICO_FLASH_APP_SIZE_BYTES != (PICO_FLASH_TOTAL_SIZE_BYTES - FLASH_STORAGE_SIZE)
#    error Linker flash region overlaps the reserved VIA EEPROM region
#endif

_Static_assert(PICO_FLASH_APP_SIZE_BYTES % FLASH_SECTOR_SIZE == 0,
               "Application flash region must be sector-aligned");

static uint8_t eeprom_cache[EEPROM_DATA_SIZE];
static uint8_t flash_record[FLASH_RECORD_PROGRAM_SIZE] __attribute__((aligned(4)));
static uint8_t current_slot = UINT8_MAX;
static uint32_t current_generation;
static uint8_t target_slot;
static uint8_t erase_sector;
static uint16_t program_page;
static uint64_t dirty_since_us;
static uint64_t retry_after_us;
static uint64_t next_operation_us;
static bool snapshot_active;
static bool host_pause_requested;
static bool host_resume_requested;
static bool dirty;
static bool error_pending;
static int pending_error_code;

static uint32_t crc32(const uint8_t *data, size_t length) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      uint32_t const mask = (uint32_t)-(int32_t)(crc & 1u);
      crc = (crc >> 1) ^ (0xEDB88320u & mask);
    }
  }
  return ~crc;
}

static bool generation_is_newer(uint32_t candidate, uint32_t current) {
  return (int32_t)(candidate - current) > 0;
}

static uint32_t slot_flash_offset(uint8_t slot) {
  return PICO_FLASH_APP_SIZE_BYTES + ((uint32_t)slot * FLASH_SLOT_SIZE);
}

static void load_flash_slots(uint32_t storage_offset) {
  for (uint8_t slot = 0; slot < FLASH_SLOT_COUNT; slot++) {
    uint32_t const offset = storage_offset + ((uint32_t)slot * FLASH_SLOT_SIZE);
    uint8_t const *const flash_data = (uint8_t const *)(XIP_BASE + offset);
    flash_record_header_t header;
    memcpy(&header, flash_data, sizeof(header));

    if (header.magic != FLASH_STORAGE_MAGIC ||
        header.version != FLASH_STORAGE_VERSION ||
        header.data_size != EEPROM_DATA_SIZE ||
        crc32(flash_data + sizeof(header), EEPROM_DATA_SIZE) != header.crc32) {
      continue;
    }

    if (current_slot == UINT8_MAX ||
        generation_is_newer(header.generation, current_generation)) {
      memcpy(eeprom_cache, flash_data + sizeof(header), EEPROM_DATA_SIZE);
      current_slot = slot;
      current_generation = header.generation;
    }
  }
}

static void report_error(int error_code) {
  pending_error_code = error_code;
  error_pending = true;
}

static void resume_host_after_flash(void) {
  if (host_pause_requested) {
    qmk_pico_host_flash_request_resume();
    host_pause_requested = false;
    host_resume_requested = true;
  }
}

void eeprom_driver_init(void) {
  memset(eeprom_cache, 0xFF, sizeof(eeprom_cache));
  current_slot = UINT8_MAX;
  current_generation = 0;
  dirty = false;
  error_pending = false;

  load_flash_slots(PICO_FLASH_APP_SIZE_BYTES);
  if (current_slot == UINT8_MAX) {
    load_flash_slots(PICO_FLASH_APP_SIZE_BYTES - FLASH_STORAGE_SIZE);
  }
}

void eeprom_driver_erase(void) {
  memset(eeprom_cache, 0xFF, sizeof(eeprom_cache));
  dirty = true;
  dirty_since_us = time_us_64();
}

static bool clamp_eeprom_range(const void *address, size_t *length, size_t *offset) {
  intptr_t const requested_offset = (intptr_t)address;
  if (requested_offset < 0 || (size_t)requested_offset >= EEPROM_DATA_SIZE) {
    report_error(PICO_ERROR_INVALID_ARG);
    *length = 0;
    return false;
  }

  *offset = (size_t)requested_offset;
  if (*length > EEPROM_DATA_SIZE - *offset) {
    *length = EEPROM_DATA_SIZE - *offset;
    report_error(PICO_ERROR_INVALID_ARG);
  }
  return true;
}

void eeprom_read_block(void *buffer, const void *address, size_t length) {
  memset(buffer, 0xFF, length);
  size_t offset;
  if (clamp_eeprom_range(address, &length, &offset) && length > 0) {
    memcpy(buffer, eeprom_cache + offset, length);
  }
}

void eeprom_write_block(const void *buffer, void *address, size_t length) {
  size_t offset;
  if (!clamp_eeprom_range(address, &length, &offset) || length == 0) {
    return;
  }

  if (memcmp(eeprom_cache + offset, buffer, length) != 0) {
    memcpy(eeprom_cache + offset, buffer, length);
    dirty = true;
    dirty_since_us = time_us_64();
  }
}

static void __not_in_flash_func(perform_flash_operation)(void *param) {
  flash_operation_t const *operation = param;
  if (operation->type == FLASH_OPERATION_ERASE) {
    flash_range_erase(operation->offset, FLASH_SECTOR_SIZE);
  } else {
    flash_range_program(operation->offset, operation->data, FLASH_PAGE_SIZE);
  }
}

void qmk_pico_flash_eeprom_task(void) {
  uint64_t const now = time_us_64();
  if (host_resume_requested) {
    if (!qmk_pico_host_flash_is_running()) {
      return;
    }
    host_resume_requested = false;
  }

  if (!dirty || now < retry_after_us) {
    return;
  }

  if (!snapshot_active) {
    if (now - dirty_since_us < FLASH_WRITE_DELAY_US) {
      return;
    }

    target_slot = current_slot == UINT8_MAX
                      ? 0
                      : (uint8_t)((current_slot + 1u) % FLASH_SLOT_COUNT);
    uint32_t const next_generation = current_generation + 1u;
    memset(flash_record, 0xFF, sizeof(flash_record));

    flash_record_header_t header = {
      .magic = FLASH_STORAGE_MAGIC,
      .generation = next_generation,
      .data_size = EEPROM_DATA_SIZE,
      .version = FLASH_STORAGE_VERSION,
      .crc32 = crc32(eeprom_cache, sizeof(eeprom_cache)),
    };
    memcpy(flash_record, &header, sizeof(header));
    memcpy(flash_record + sizeof(header), eeprom_cache, sizeof(eeprom_cache));
    erase_sector = 0;
    program_page = 0;
    snapshot_active = true;
    host_pause_requested = true;
    qmk_pico_host_flash_request_pause();
    return;
  }

  if (!qmk_pico_host_flash_is_paused()) {
    return;
  }

  if (now < next_operation_us) {
    return;
  }

  flash_operation_t operation;
  if (erase_sector < FLASH_SLOT_SECTORS) {
    operation.type = FLASH_OPERATION_ERASE;
    operation.offset = slot_flash_offset(target_slot) +
                       ((uint32_t)erase_sector * FLASH_SECTOR_SIZE);
    operation.data = NULL;
  } else if (program_page < (FLASH_RECORD_PROGRAM_SIZE / FLASH_PAGE_SIZE)) {
    operation.type = FLASH_OPERATION_PROGRAM;
    operation.offset = slot_flash_offset(target_slot) +
                       ((uint32_t)program_page * FLASH_PAGE_SIZE);
    operation.data = flash_record + ((uint32_t)program_page * FLASH_PAGE_SIZE);
  } else {
    uint32_t const next_generation = current_generation + 1u;
    uint8_t const *const stored = (uint8_t const *)(XIP_BASE + slot_flash_offset(target_slot));
    if (memcmp(stored, flash_record, sizeof(flash_record)) != 0) {
      report_error(PICO_ERROR_IO);
      snapshot_active = false;
      retry_after_us = now + FLASH_RETRY_DELAY_US;
      resume_host_after_flash();
      return;
    }

    current_slot = target_slot;
    current_generation = next_generation;
    snapshot_active = false;
    retry_after_us = 0;
    if (memcmp(eeprom_cache, flash_record + sizeof(flash_record_header_t),
               sizeof(eeprom_cache)) == 0) {
      dirty = false;
    } else {
      dirty_since_us = now;
    }
    resume_host_after_flash();
    return;
  }

  int const result = flash_safe_execute(perform_flash_operation, &operation,
                                        FLASH_OPERATION_TIMEOUT_MS);
  if (result != PICO_OK) {
    report_error(result);
    snapshot_active = false;
    retry_after_us = time_us_64() + FLASH_RETRY_DELAY_US;
    resume_host_after_flash();
    return;
  }

  if (operation.type == FLASH_OPERATION_ERASE) {
    erase_sector++;
  } else {
    program_page++;
  }
  next_operation_us = time_us_64() + FLASH_OPERATION_INTERVAL_US;
}

bool qmk_pico_flash_eeprom_take_error(int *error_code) {
  if (!error_pending) {
    return false;
  }
  *error_code = pending_error_code;
  error_pending = false;
  return true;
}
