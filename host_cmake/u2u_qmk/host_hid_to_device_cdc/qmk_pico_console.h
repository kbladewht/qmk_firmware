#pragma once

#include <stdint.h>

#define QMK_PICO_CONSOLE_READY_TOKEN 0xA5

void qmk_pico_console_init(void);
void qmk_pico_console_task(void);
void qmk_pico_console_client_ready(void);
uint32_t qmk_pico_log_write(void const *data, uint32_t length);
uint32_t qmk_pico_log_write_str(char const *text);
