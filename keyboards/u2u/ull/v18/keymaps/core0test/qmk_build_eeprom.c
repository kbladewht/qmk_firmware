// SPDX-License-Identifier: GPL-2.0-or-later

/* The standalone QMK build uses this RAM backend; the Pico CMake target links
 * qmk_pico_flash_eeprom.c instead. */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "eeprom_driver.h"

#define EEPROM_DATA_SIZE 20480u

static uint8_t eeprom_data[EEPROM_DATA_SIZE];

void eeprom_driver_init(void) {
  memset(eeprom_data, 0xFF, sizeof(eeprom_data));
}

void eeprom_driver_erase(void) {
  memset(eeprom_data, 0xFF, sizeof(eeprom_data));
}

void eeprom_read_block(void *buffer, const void *address, size_t length) {
  intptr_t const offset = (intptr_t)address;
  memset(buffer, 0xFF, length);
  if (offset >= 0 && (size_t)offset < EEPROM_DATA_SIZE) {
    if (length > EEPROM_DATA_SIZE - (size_t)offset) {
      length = EEPROM_DATA_SIZE - (size_t)offset;
    }
    memcpy(buffer, eeprom_data + offset, length);
  }
}

void eeprom_write_block(const void *buffer, void *address, size_t length) {
  intptr_t const offset = (intptr_t)address;
  if (offset >= 0 && (size_t)offset < EEPROM_DATA_SIZE) {
    if (length > EEPROM_DATA_SIZE - (size_t)offset) {
      length = EEPROM_DATA_SIZE - (size_t)offset;
    }
    memcpy(eeprom_data + offset, buffer, length);
  }
}
