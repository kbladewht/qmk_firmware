// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "eeprom.h"

uint8_t eeconfig_read_EECONFIG_SEND_MODE(void);
uint8_t get_curr_ram_channel_delay(void);
uint8_t get_curr_ram_channel(void);
void eeconfig_write_EECONFIG_SEND_MODE(uint8_t val);
void update_curr_ram_BLE_by52810(uint8_t val);

void board_init_3m(void);
