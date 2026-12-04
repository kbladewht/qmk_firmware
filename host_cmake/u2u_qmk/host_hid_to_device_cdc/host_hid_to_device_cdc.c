/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2019 Ha Thach (tinyusb.org)
 *                    sekigon-gonnoc
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 */

// This example runs both host and device concurrently. The USB host receive
// reports from HID device and print it out over USB Device CDC interface.
// For TinyUSB roothub port0 is native usb controller, roothub port1 is
// pico-pio-usb.

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "hardware/clocks.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/bootrom.h"
#include "pico/flash.h"
#include "pico/time.h"

#include "pio_usb.h"
#include "tusb.h"
#include "host/hcd.h"
#include "joystick_hid.h"
#include "qmk_pico_console.h"
#include "rgb_led.h"

void qmk_pico_core_init(void);
void qmk_pico_core_task(void);
void qmk_pico_raw_hid_task(void);
uint32_t qmk_pico_raw_hid_dropped_reports(void);
void qmk_pico_flash_eeprom_task(void);
bool qmk_pico_flash_eeprom_take_error(int *error_code);
void raw_hid_receive(uint8_t *data, uint8_t length);

//--------------------------------------------------------------------+
// MACRO CONSTANT TYPEDEF PROTYPES
//--------------------------------------------------------------------+

// uncomment if you are using colemak layout
// #define KEYBOARD_COLEMAK

#ifdef KEYBOARD_COLEMAK
const uint8_t colemak[128] = {
  0  ,  0,  0,  0,  0,  0,  0, 22,
  9  , 23,  7,  0, 24, 17,  8, 12,
  0  , 14, 28, 51,  0, 19, 21, 10,
  15 ,  0,  0,  0, 13,  0,  0,  0,
  0  ,  0,  0,  0,  0,  0,  0,  0,
  0  ,  0,  0,  0,  0,  0,  0,  0,
  0  ,  0,  0, 18,  0,  0,  0,  0,
  0  ,  0,  0,  0,  0,  0,  0,  0,
  0  ,  0,  0,  0,  0,  0,  0,  0,
  0  ,  0,  0,  0,  0,  0,  0,  0
};
#endif

static uint8_t const keycode2ascii[128][2] =  { HID_KEYCODE_TO_ASCII };

static volatile uint32_t pio_usb_attach_events;
static volatile uint32_t pio_usb_remove_events;
static volatile uint8_t pio_usb_last_event_rhport;

typedef enum {
  HOST_FLASH_RUNNING,
  HOST_FLASH_PAUSE_REQUESTED,
  HOST_FLASH_PAUSED,
  HOST_FLASH_RESUME_REQUESTED,
} host_flash_state_t;

static volatile uint32_t host_flash_state;

static void host_flash_state_set(host_flash_state_t state) {
  __dmb();
  host_flash_state = (uint32_t)state;
  __dmb();
}

static host_flash_state_t host_flash_state_get(void) {
  __dmb();
  return (host_flash_state_t)host_flash_state;
}

void qmk_pico_host_flash_request_pause(void) {
  if (host_flash_state_get() == HOST_FLASH_RUNNING) {
    host_flash_state_set(HOST_FLASH_PAUSE_REQUESTED);
  }
}

bool qmk_pico_host_flash_is_paused(void) {
  return host_flash_state_get() == HOST_FLASH_PAUSED;
}

void qmk_pico_host_flash_request_resume(void) {
  if (host_flash_state_get() == HOST_FLASH_PAUSED) {
    host_flash_state_set(HOST_FLASH_RESUME_REQUESTED);
  }
}

bool qmk_pico_host_flash_is_running(void) {
  return host_flash_state_get() == HOST_FLASH_RUNNING;
}

/*------------- MAIN -------------*/

// core1: handle host events
void core1_main() {
  if (!flash_safe_execute_core_init()) {
    panic("Flash safety init failed on core1");
  }
  sleep_ms(10);

  // Use tuh_configure() to pass pio configuration to the host stack
  // Note: tuh_configure() must be called before
  pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
  tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);

  // To run USB SOF interrupt in core1, init host stack for pio_usb (roothub
  // port1) on core1
  tuh_init(1);

  uint32_t last_heartbeat_ms = 0;
  uint32_t last_host_status_ms = 0;
  uint32_t heartbeat_count = 0;
  uint32_t seen_attach_events = 0;
  uint32_t seen_remove_events = 0;
  uint32_t last_line_check_ms = 0;
  bool line_state_known = false;
  bool previous_connected = false;
  while (true) {
    host_flash_state_t const flash_state = host_flash_state_get();
    if (flash_state == HOST_FLASH_PAUSE_REQUESTED) {
      pio_usb_host_stop();
      host_flash_state_set(HOST_FLASH_PAUSED);
      qmk_pico_log_write_str("[PIO-USB] paused for Flash\r\n");
      tud_cdc_write_flush();
    } else if (flash_state == HOST_FLASH_RESUME_REQUESTED) {
      pio_usb_host_resume_signal();
      pio_usb_host_restart();
      host_flash_state_set(HOST_FLASH_RUNNING);
      qmk_pico_log_write_str("[PIO-USB] resumed after Flash\r\n");
      tud_cdc_write_flush();
    }

    if (host_flash_state_get() == HOST_FLASH_RUNNING) {
      tuh_task(); // tinyusb host task
    }

    if (pio_usb_attach_events != seen_attach_events) {
      seen_attach_events = pio_usb_attach_events;
      char message[64];
      int const length = snprintf(message, sizeof(message),
                                  "[PIO-USB] attach event on rhport %u\r\n",
                                  pio_usb_last_event_rhport);
      if (length > 0) qmk_pico_log_write(message, (uint32_t) length);
      tud_cdc_write_flush();
    }
    if (pio_usb_remove_events != seen_remove_events) {
      seen_remove_events = pio_usb_remove_events;
      char message[64];
      int const length = snprintf(message, sizeof(message),
                                  "[PIO-USB] remove event on rhport %u\r\n",
                                  pio_usb_last_event_rhport);
      if (length > 0) qmk_pico_log_write(message, (uint32_t) length);
      tud_cdc_write_flush();
    }

    uint32_t const now_ms = to_ms_since_boot(get_absolute_time());
    if (now_ms - last_line_check_ms >= 1000) {
      last_line_check_ms = now_ms;
      bool const connected = hcd_port_connect_status(1);
      if (!line_state_known || connected != previous_connected) {
        qmk_pico_log_write_str(connected
                                 ? "[PIO-USB] line state: connected\r\n"
                                 : "[PIO-USB] line state: disconnected\r\n");
        tud_cdc_write_flush();
        previous_connected = connected;
        line_state_known = true;
      }
    }

    if (tud_cdc_n_ready(0) && now_ms - last_heartbeat_ms >= 2000) {
      last_heartbeat_ms = now_ms;
      char heartbeat_message[48];
      snprintf(heartbeat_message, sizeof(heartbeat_message),
               "[heartbeat %lu] device alive\r\n",
               (unsigned long) ++heartbeat_count);
      qmk_pico_log_write_str(heartbeat_message);
      tud_cdc_write_flush();
    }

    if (tud_cdc_n_ready(0) && now_ms - last_host_status_ms >= 2000) {
      last_host_status_ms = now_ms;
      uint8_t const hid_count = tuh_hid_instance_count(1);
      uint8_t const protocol = hid_count ? tuh_hid_interface_protocol(1, 0) : 0xff;
      char message[128];
      int const length = snprintf(message, sizeof(message),
                                  "[HOST] conn=%u mounted=%u hid=%u proto=%u attach=%lu remove=%lu\r\n",
                                  (unsigned int) hcd_port_connect_status(1),
                                  (unsigned int) tuh_mounted(1),
                                  (unsigned int) hid_count,
                                  (unsigned int) protocol,
                                  (unsigned long) pio_usb_attach_events,
                                  (unsigned long) pio_usb_remove_events);
      if (length > 0) qmk_pico_log_write(message, (uint32_t) length);
      tud_cdc_write_flush();
    }
  }
}

// core0: handle device events
int main(void) {
  static uint32_t reported_raw_hid_dropped_reports;


  // default 125MHz is not appropreate. Sysclock should be multiple of 12MHz.
  set_sys_clock_khz(120000, true);
  if (!flash_safe_execute_core_init()) {
    panic("Flash safety init failed on core0");
  }

  rgb_led_init();
  qmk_pico_console_init();

  // Initialize native USB Device before starting the independent PIO USB Host.
  uint64_t const usb_init_started_us = time_us_64();
  if (!tud_init(0)) {
    panic("USB device init failed");
  }

  multicore_reset_core1();
  // PIO USB Host tasks run in core1; native USB Device remains on core0.
  multicore_launch_core1(core1_main);

  while (!tud_mounted()) {
    tud_task();
    rgb_led_task();
    tud_cdc_write_flush();
    sleep_ms(1);
  }

  uint64_t const usb_configured_us = time_us_64();
  char startup_message[80];
  int startup_length = snprintf(
      startup_message, sizeof(startup_message),
      "[USB] configured after %lu ms\r\n",
      (unsigned long)((usb_configured_us - usb_init_started_us) / 1000u));
  if (startup_length > 0) {
    qmk_pico_log_write(startup_message, (uint32_t)startup_length);
  }

  qmk_pico_log_write_str("[QMK] core init started\r\n");
  uint64_t const qmk_init_started_us = time_us_64();
  qmk_pico_core_init();
  uint32_t const qmk_init_elapsed_ms =
      (uint32_t)((time_us_64() - qmk_init_started_us) / 1000u);
  startup_length = snprintf(
      startup_message, sizeof(startup_message),
      "[QMK] core init took %lu.%03lu s\r\n",
      (unsigned long)(qmk_init_elapsed_ms / 1000u),
      (unsigned long)(qmk_init_elapsed_ms % 1000u));
  if (startup_length > 0) {
    qmk_pico_log_write(startup_message, (uint32_t)startup_length);
  }

  while (true) {
    tud_task(); // tinyusb device task
    qmk_pico_core_task();
    qmk_pico_raw_hid_task();
    qmk_pico_flash_eeprom_task();
    qmk_pico_console_task();
    if (tud_cdc_n_ready(0)) {
      uint32_t const dropped_reports = qmk_pico_raw_hid_dropped_reports();
      if (dropped_reports != reported_raw_hid_dropped_reports) {
        char message[64];
        int const length = snprintf(message, sizeof(message),
                                    "[VIA] Raw HID reports dropped: %lu\r\n",
                                    (unsigned long)dropped_reports);
        if (length > 0) qmk_pico_log_write(message, (uint32_t) length);
        reported_raw_hid_dropped_reports = dropped_reports;
      }

      int error_code;
      if (qmk_pico_flash_eeprom_take_error(&error_code)) {
        char message[64];
        int const length = snprintf(message, sizeof(message),
                                    "[VIA] EEPROM flash error: %d\r\n",
                                    error_code);
        if (length > 0) qmk_pico_log_write(message, (uint32_t) length);
      }
    }
    rgb_led_task();
    tud_cdc_write_flush();
  }

  return 0;
}

void tuh_event_hook_cb(uint8_t rhport, uint32_t eventid, bool in_isr)
{
  (void) in_isr;
  if (eventid == HCD_EVENT_DEVICE_ATTACH) {
    pio_usb_last_event_rhport = rhport;
    pio_usb_attach_events++;
  } else if (eventid == HCD_EVENT_DEVICE_REMOVE) {
    pio_usb_last_event_rhport = rhport;
    pio_usb_remove_events++;
  }
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                               hid_report_type_t report_type, uint8_t* buffer,
                               uint16_t reqlen)
{
  (void) instance;
  (void) report_id;
  (void) report_type;
  (void) buffer;
  (void) reqlen;
  return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type, uint8_t const* buffer,
                           uint16_t bufsize)
{
  if (instance == 2 && report_id == 0 &&
      report_type == HID_REPORT_TYPE_OUTPUT && bufsize == 1 &&
      buffer[0] == QMK_PICO_CONSOLE_READY_TOKEN) {
    qmk_pico_console_client_ready();
    return;
  }

  if (instance != 1 || report_id != 0 ||
      report_type != HID_REPORT_TYPE_OUTPUT || bufsize != 32) {
    return;
  }

  uint8_t raw_report[32];
  memcpy(raw_report, buffer, sizeof(raw_report));
  raw_hid_receive(raw_report, sizeof(raw_report));
}

//--------------------------------------------------------------------+
// Device CDC
//--------------------------------------------------------------------+

// Invoked when CDC interface received data from host
void tud_cdc_rx_cb(uint8_t itf)
{
  static char command[8];
  static size_t command_length = 0;
  static bool command_overflow = false;

  char buf[64];
  uint32_t count = tud_cdc_read(buf, sizeof(buf));

  if (itf != 0) return;

  for (uint32_t i = 0; i < count; i++) {
    char const ch = buf[i];
    if (ch == '\r' || ch == '\n') {
      if (!command_overflow && command_length == 3 &&
          memcmp(command, "dfu", 3) == 0) {
        reset_usb_boot(0, 0);
      }
      command_length = 0;
      command_overflow = false;
    } else if (!command_overflow) {
      if (command_length < sizeof(command)) {
        command[command_length++] = ch;
      } else {
        command_length = 0;
        command_overflow = true;
      }
    }
  }
}

//--------------------------------------------------------------------+
// Host HID
//--------------------------------------------------------------------+

// Invoked when device with hid interface is mounted
// Report descriptor is also available for use. tuh_hid_parse_report_descriptor()
// can be used to parse common/simple enough descriptor.
// Note: if report descriptor length > CFG_TUH_ENUMERATION_BUFSIZE, it will be skipped
// therefore report_desc = NULL, desc_len = 0
void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance, uint8_t const* desc_report, uint16_t desc_len)
{
  // Interface protocol (hid_interface_protocol_enum_t)
  const char* protocol_str[] = { "None", "Keyboard", "Mouse" };
  uint8_t const itf_protocol = tuh_hid_interface_protocol(dev_addr, instance);

  uint16_t vid, pid;
  tuh_vid_pid_get(dev_addr, &vid, &pid);

  char tempbuf[256];
  int count = sprintf(tempbuf, "[%04x:%04x][%u] HID Interface%u, Protocol = %s\r\n", vid, pid, dev_addr, instance, protocol_str[itf_protocol]);

  qmk_pico_log_write(tempbuf, (uint32_t) count);
  tud_cdc_write_flush();

  // Generic HID interfaces include many joysticks and gamepads.
  bool is_joystick = false;
  if (itf_protocol == HID_ITF_PROTOCOL_NONE) {
    is_joystick = joystick_hid_mount(dev_addr, instance, desc_report, desc_len);
  }

  // Receive reports from boot keyboards/mice and generic HID interfaces.
  // tuh_hid_report_received_cb() will be invoked when report is available
  if (itf_protocol == HID_ITF_PROTOCOL_KEYBOARD ||
      itf_protocol == HID_ITF_PROTOCOL_MOUSE ||
      itf_protocol == HID_ITF_PROTOCOL_NONE || is_joystick)
  {
    if ( !tuh_hid_receive_report(dev_addr, instance) )
    {
      qmk_pico_log_write_str("Error: cannot request report\r\n");
    }
  }
}

// Invoked when device with hid interface is un-mounted
void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance)
{
  joystick_hid_unmount(instance);

  char tempbuf[256];
  int count = sprintf(tempbuf, "[%u] HID Interface%u is unmounted\r\n", dev_addr, instance);
  qmk_pico_log_write(tempbuf, (uint32_t) count);
  tud_cdc_write_flush();

  if (tuh_hid_interface_protocol(dev_addr, instance) == HID_ITF_PROTOCOL_KEYBOARD &&
      tud_hid_n_ready(0)) {
    static uint8_t const released_keys[6] = { 0 };
    (void) tud_hid_n_keyboard_report(0, 0, 0, released_keys);
  }
}

void tuh_mount_cb(uint8_t dev_addr)
{
  uint16_t vid, pid;
  tuh_vid_pid_get(dev_addr, &vid, &pid);

  char message[64];
  int const length = snprintf(message, sizeof(message),
                              "[USB] Device %u mounted: %04x:%04x\r\n",
                              dev_addr, vid, pid);
  if (length > 0) {
    qmk_pico_log_write(message, (uint32_t) length);
    tud_cdc_write_flush();
  }
}

// look up new key in previous keys
static inline bool find_key_in_report(hid_keyboard_report_t const *report, uint8_t keycode)
{
  for(uint8_t i=0; i<6; i++)
  {
    if (report->keycode[i] == keycode)  return true;
  }

  return false;
}


// convert hid keycode to ascii and print via usb device CDC (ignore non-printable)
static void process_kbd_report(uint8_t dev_addr, hid_keyboard_report_t const *report)
{
  (void) dev_addr;
  if (tud_hid_n_ready(0)) {
    (void) tud_hid_n_keyboard_report(0, 0, report->modifier, report->keycode);
  }

  static hid_keyboard_report_t prev_report = { 0, 0, {0} }; // previous report to check key released
  if (report->modifier & (uint8_t) ~prev_report.modifier) {
    rgb_led_request_blink();
  }

  bool flush = false;

  for(uint8_t i=0; i<6; i++)
  {
    uint8_t keycode = report->keycode[i];
    if ( keycode )
    {
      if ( find_key_in_report(&prev_report, keycode) )
      {
        // exist in previous report means the current key is holding
      }else
      {
        // not existed in previous report means the current key is pressed
        rgb_led_request_blink();

        // remap the key code for Colemak layout
        #ifdef KEYBOARD_COLEMAK
        uint8_t colemak_key_code = colemak[keycode];
        if (colemak_key_code != 0) keycode = colemak_key_code;
        #endif

        bool const is_shift = report->modifier & (KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_RIGHTSHIFT);
        uint8_t ch = keycode2ascii[keycode][is_shift ? 1 : 0];

        if (ch)
        {
          if (ch == '\n') qmk_pico_log_write("\r", 1);
          qmk_pico_log_write(&ch, 1);
          flush = true;
        }
      }
    }
    // TODO example skips key released
  }

  if (flush) tud_cdc_write_flush();

  prev_report = *report;
}

// send mouse report to usb device CDC
static void process_mouse_report(uint8_t dev_addr, hid_mouse_report_t const * report)
{
  //------------- button state  -------------//
  //uint8_t button_changed_mask = report->buttons ^ prev_report.buttons;
  char l = report->buttons & MOUSE_BUTTON_LEFT   ? 'L' : '-';
  char m = report->buttons & MOUSE_BUTTON_MIDDLE ? 'M' : '-';
  char r = report->buttons & MOUSE_BUTTON_RIGHT  ? 'R' : '-';

  char tempbuf[32];
  int count = sprintf(tempbuf, "[%u] %c%c%c %d %d %d\r\n", dev_addr, l, m, r, report->x, report->y, report->wheel);

  qmk_pico_log_write(tempbuf, (uint32_t) count);
  tud_cdc_write_flush();
}

// Invoked when received report from device via interrupt endpoint
void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance, uint8_t const* report, uint16_t len)
{
  uint8_t const itf_protocol = tuh_hid_interface_protocol(dev_addr, instance);

  switch(itf_protocol)
  {
    case HID_ITF_PROTOCOL_KEYBOARD:
      if (len >= sizeof(hid_keyboard_report_t)) {
        process_kbd_report(dev_addr, (hid_keyboard_report_t const*) report);
      }
    break;

    case HID_ITF_PROTOCOL_MOUSE:
      process_mouse_report(dev_addr, (hid_mouse_report_t const*) report );
    break;

    default:
      joystick_hid_process_report(dev_addr, instance, report, len);
    break;
  }

  // continue to request to receive report
  if ( !tuh_hid_receive_report(dev_addr, instance) )
  {
    qmk_pico_log_write_str("Error: cannot request report\r\n");
  }
}