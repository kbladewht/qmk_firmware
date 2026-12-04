#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "host_driver.h"
#include "tusb.h"

#define VIA_RAW_HID_INSTANCE 1
#define VIA_RAW_HID_REPORT_SIZE 32
#define VIA_RAW_HID_QUEUE_SIZE 4

static uint8_t report_queue[VIA_RAW_HID_QUEUE_SIZE][VIA_RAW_HID_REPORT_SIZE];
static uint8_t queue_head;
static uint8_t queue_count;
static uint32_t dropped_reports;

void host_set_driver(host_driver_t *driver);

static void send_raw_hid(uint8_t *data, uint8_t length) {
  if (length != VIA_RAW_HID_REPORT_SIZE || queue_count == VIA_RAW_HID_QUEUE_SIZE) {
    dropped_reports++;
    return;
  }

  uint8_t const tail = (uint8_t)((queue_head + queue_count) % VIA_RAW_HID_QUEUE_SIZE);
  memcpy(report_queue[tail], data, VIA_RAW_HID_REPORT_SIZE);
  queue_count++;
}

static host_driver_t raw_hid_driver = {
  .send_raw_hid = send_raw_hid,
};

void qmk_pico_raw_hid_init(void) {
  host_set_driver(&raw_hid_driver);
}

void qmk_pico_raw_hid_task(void) {
  if (queue_count == 0 || !tud_hid_n_ready(VIA_RAW_HID_INSTANCE)) {
    return;
  }

  if (tud_hid_n_report(VIA_RAW_HID_INSTANCE, 0, report_queue[queue_head],
                       VIA_RAW_HID_REPORT_SIZE)) {
    queue_head = (uint8_t)((queue_head + 1) % VIA_RAW_HID_QUEUE_SIZE);
    queue_count--;
  }
}

uint32_t qmk_pico_raw_hid_dropped_reports(void) {
  return dropped_reports;
}
