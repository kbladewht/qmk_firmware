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
#define FLASH_STORAGE_SIZE (256u * 1024u)
#define FLASH_SLOT_SECTORS 6u
#define FLASH_SLOT_SIZE (FLASH_SECTOR_SIZE * FLASH_SLOT_SECTORS)
#define FLASH_SLOT_COUNT (FLASH_STORAGE_SIZE / FLASH_SLOT_SIZE)
#define FLASH_STORAGE_MAGIC 0x564D4B51u
#define FLASH_STORAGE_VERSION 1u
#define FLASH_WRITE_DELAY_US 500000u
#define FLASH_RETRY_DELAY_US 2000000u
#define FLASH_OPERATION_TIMEOUT_MS 1000u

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

_Static_assert(sizeof(flash_record_header_t) == 16, "Unexpected flash record header size");
_Static_assert(FLASH_STORAGE_SIZE % FLASH_SECTOR_SIZE == 0, "Flash storage must be sector-aligned");
_Static_assert(FLASH_RECORD_PROGRAM_SIZE <= FLASH_SLOT_SIZE, "EEPROM snapshot does not fit in a flash slot");
_Static_assert(FLASH_SLOT_COUNT > 1, "Flash storage must contain multiple snapshot slots");

#if !defined(PICO_FLASH_SIZE_BYTES)
#    error PICO_FLASH_SIZE_BYTES must describe the physical flash capacity
#endif

#if PICO_FLASH_SIZE_BYTES <= FLASH_STORAGE_SIZE
#    error Reserved VIA EEPROM region exceeds physical flash capacity
#endif

static uint8_t eeprom_cache[EEPROM_DATA_SIZE];
static uint8_t flash_record[FLASH_RECORD_PROGRAM_SIZE] __attribute__((aligned(4)));
static uint8_t current_slot = UINT8_MAX;
static uint32_t current_generation;
static uint64_t dirty_since_us;
static uint64_t retry_after_us;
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
  return (PICO_FLASH_SIZE_BYTES - FLASH_STORAGE_SIZE) + ((uint32_t)slot * FLASH_SLOT_SIZE);
}

static void report_error(int error_code) {
  pending_error_code = error_code;
  error_pending = true;
}

void eeprom_driver_init(void) {
  memset(eeprom_cache, 0xFF, sizeof(eeprom_cache));
  current_slot = UINT8_MAX;
  current_generation = 0;
  dirty = false;
  error_pending = false;

  for (uint8_t slot = 0; slot < FLASH_SLOT_COUNT; slot++) {
    uint32_t const offset = slot_flash_offset(slot);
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

static void __not_in_flash_func(write_flash_snapshot)(void *param) {
  uint32_t const offset = *(uint32_t *)param;
  flash_range_erase(offset, FLASH_SLOT_SIZE);
  flash_range_program(offset, flash_record, sizeof(flash_record));
}

void qmk_pico_flash_eeprom_task(void) {
  uint64_t const now = time_us_64();
  if (!dirty || now - dirty_since_us < FLASH_WRITE_DELAY_US || now < retry_after_us) {
    return;
  }

  uint8_t const target_slot = current_slot == UINT8_MAX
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

  uint32_t const offset = slot_flash_offset(target_slot);
  int const result = flash_safe_execute(write_flash_snapshot, &offset,
                                        FLASH_OPERATION_TIMEOUT_MS);
  if (result != PICO_OK) {
    report_error(result);
    retry_after_us = time_us_64() + FLASH_RETRY_DELAY_US;
    return;
  }

  current_slot = target_slot;
  current_generation = next_generation;
  dirty = false;
  retry_after_us = 0;
}

bool qmk_pico_flash_eeprom_take_error(int *error_code) {
  if (!error_pending) {
    return false;
  }
  *error_code = pending_error_code;
  error_pending = false;
  return true;
}
