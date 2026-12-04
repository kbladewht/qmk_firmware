#include <stdbool.h>
#include <string.h>

#include "hardware/sync.h"
#include "pico/critical_section.h"
#include "quantum/logging/sendchar.h"
#include "tusb.h"

#include "qmk_pico_console.h"

#define QMK_PICO_CONSOLE_HID_INSTANCE 2
#define QMK_PICO_CONSOLE_REPORT_SIZE 32
#define QMK_PICO_CONSOLE_BUFFER_SIZE 16384

static critical_section_t console_buffer_lock;
static uint8_t console_buffer[QMK_PICO_CONSOLE_BUFFER_SIZE];
static uint16_t console_buffer_head;
static uint16_t console_buffer_tail;
static uint16_t console_buffer_count;
static uint16_t console_pending_bytes;
static bool console_report_pending;
static bool console_client_ready;

static void console_enqueue(void const *data, uint32_t length) {
  uint8_t const *bytes = data;
  critical_section_enter_blocking(&console_buffer_lock);
  for (uint32_t i = 0; i < length; i++) {
    if (console_buffer_count == QMK_PICO_CONSOLE_BUFFER_SIZE) {
      break;
    }

    console_buffer[console_buffer_tail] = bytes[i];
    console_buffer_tail =
      (uint16_t)((console_buffer_tail + 1) % QMK_PICO_CONSOLE_BUFFER_SIZE);
    console_buffer_count++;
  }
  critical_section_exit(&console_buffer_lock);
}

void qmk_pico_console_init(void) {
  critical_section_init(&console_buffer_lock);
  console_buffer_head = 0;
  console_buffer_tail = 0;
  console_buffer_count = 0;
  console_pending_bytes = 0;
  console_report_pending = false;
  console_client_ready = false;
}

void qmk_pico_console_client_ready(void) {
  console_client_ready = true;
}

void qmk_pico_console_task(void) {
  if (!console_client_ready ||
      !tud_hid_n_ready(QMK_PICO_CONSOLE_HID_INSTANCE)) {
    return;
  }

  uint8_t report[QMK_PICO_CONSOLE_REPORT_SIZE] = {0};
  uint16_t bytes_to_send;

  critical_section_enter_blocking(&console_buffer_lock);
  if (console_report_pending) {
    critical_section_exit(&console_buffer_lock);
    return;
  }

  bytes_to_send = console_buffer_count < sizeof(report)
                    ? console_buffer_count : sizeof(report);
  for (uint16_t i = 0; i < bytes_to_send; i++) {
    report[i] = console_buffer[(console_buffer_head + i) %
                               QMK_PICO_CONSOLE_BUFFER_SIZE];
  }
  if (bytes_to_send > 0) {
    console_pending_bytes = bytes_to_send;
    console_report_pending = true;
  }
  critical_section_exit(&console_buffer_lock);

  if (bytes_to_send == 0) {
    return;
  }

  if (!tud_hid_n_report(QMK_PICO_CONSOLE_HID_INSTANCE, 0, report,
                        sizeof(report))) {
    critical_section_enter_blocking(&console_buffer_lock);
    console_pending_bytes = 0;
    console_report_pending = false;
    critical_section_exit(&console_buffer_lock);
  }
}

void tud_hid_report_complete_cb(uint8_t instance, uint8_t const *report,
                                uint16_t len) {
  (void)report;
  (void)len;
  if (instance != QMK_PICO_CONSOLE_HID_INSTANCE) {
    return;
  }

  critical_section_enter_blocking(&console_buffer_lock);
  if (console_report_pending) {
    // Keep queued startup logs until the host completes the HID read.
    console_buffer_head =
      (uint16_t)((console_buffer_head + console_pending_bytes) %
                 QMK_PICO_CONSOLE_BUFFER_SIZE);
    console_buffer_count -= console_pending_bytes;
    console_pending_bytes = 0;
    console_report_pending = false;
  }
  critical_section_exit(&console_buffer_lock);
}

void tud_hid_report_failed_cb(uint8_t instance, hid_report_type_t report_type,
                              uint8_t const *report, uint16_t xferred_bytes) {
  (void)report_type;
  (void)report;
  (void)xferred_bytes;
  if (instance != QMK_PICO_CONSOLE_HID_INSTANCE) {
    return;
  }

  critical_section_enter_blocking(&console_buffer_lock);
  console_pending_bytes = 0;
  console_report_pending = false;
  critical_section_exit(&console_buffer_lock);
}

void tud_umount_cb(void) {
  critical_section_enter_blocking(&console_buffer_lock);
  console_pending_bytes = 0;
  console_report_pending = false;
  console_client_ready = false;
  critical_section_exit(&console_buffer_lock);
}

uint32_t qmk_pico_log_write(void const *data, uint32_t length) {
  console_enqueue(data, length);
  return tud_cdc_write(data, length);
}

uint32_t qmk_pico_log_write_str(char const *text) {
  return qmk_pico_log_write(text, (uint32_t)strlen(text));
}

int8_t sendchar(uint8_t c) {
  (void)qmk_pico_log_write(&c, 1);
  return 0;
}
