#include <stdio.h>
#include <stdint.h>

#include "pico/time.h"

#include "qmk_pico_console.h"

void keyboard_setup(void);
void keyboard_init(void);
void keyboard_task(void);

void qmk_pico_raw_hid_init(void);

static void log_init_phase(char const *phase, uint64_t started_us) {
  uint32_t const elapsed_ms = (uint32_t)((time_us_64() - started_us) / 1000u);
  char message[72];
  int const length = snprintf(message, sizeof(message),
                              "[QMK] %s took %lu.%03lu s\r\n", phase,
                              (unsigned long)(elapsed_ms / 1000u),
                              (unsigned long)(elapsed_ms % 1000u));
  if (length > 0) {
    qmk_pico_log_write(message, (uint32_t)length);
  }
}

void qmk_pico_core_init(void) {
  uint64_t started_us = time_us_64();
  keyboard_setup();
  log_init_phase("keyboard_setup", started_us);

  started_us = time_us_64();
  keyboard_init();
  log_init_phase("keyboard_init", started_us);

  started_us = time_us_64();
  qmk_pico_raw_hid_init();
  log_init_phase("raw HID init", started_us);
}

void qmk_pico_init_trace(char const *message) {
  qmk_pico_log_write_str(message);
}

void qmk_pico_core_task(void) {
  keyboard_task();
}
