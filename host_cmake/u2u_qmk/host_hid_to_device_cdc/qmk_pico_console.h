#pragma once

#include <stdint.h>

void qmk_pico_console_init(void);
void qmk_pico_console_task(void);
uint32_t qmk_pico_log_write(void const *data, uint32_t length);
uint32_t qmk_pico_log_write_str(char const *text);
