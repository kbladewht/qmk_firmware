#pragma once

#include <stdint.h>

void qmk_boot_init(void);
void qmk_boot_task(void);
void qmk_boot_process_keyboard_report(uint8_t modifier, uint8_t const keycode[6]);
void qmk_boot_release_all(void);
