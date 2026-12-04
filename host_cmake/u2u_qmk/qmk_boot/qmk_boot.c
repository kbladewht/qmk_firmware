#include "qmk_boot.h"

#include "pico/time.h"
#include "tusb.h"

static uint8_t  qmk_modifier;
static uint8_t  qmk_keycode[6];
static uint32_t qmk_report_updates;
static uint32_t qmk_last_alive_ms;

static void qmk_boot_log(char const *message) {
  if (tud_cdc_n_ready(0)) {
    tud_cdc_write_str(message);
    tud_cdc_write_flush();
  }
}

void qmk_boot_init(void) {
  qmk_modifier       = 0;
  qmk_keycode[0]     = 0;
  qmk_keycode[1]     = 0;
  qmk_keycode[2]     = 0;
  qmk_keycode[3]     = 0;
  qmk_keycode[4]     = 0;
  qmk_keycode[5]     = 0;
  qmk_report_updates = 0;
  qmk_last_alive_ms  = to_ms_since_boot(get_absolute_time());
  qmk_boot_log("[QMK-BOOT] init\r\n");
}

void qmk_boot_set_keyboard_report(uint8_t modifier, uint8_t const keycode[6]) {
  qmk_modifier = modifier;
  for (int i = 0; i < 6; i++) {
    qmk_keycode[i] = keycode[i];
  }
  qmk_report_updates++;
}

void qmk_boot_task(void) {
  uint32_t const now_ms = to_ms_since_boot(get_absolute_time());
  if (now_ms - qmk_last_alive_ms >= 5000) {
    qmk_last_alive_ms = now_ms;
    char message[80];
    int const length = snprintf(message, sizeof(message),
                                "[QMK-BOOT] alive reports=%u mod=%02x keys=%02x%02x%02x%02x%02x%02x\r\n",
                                (unsigned int)qmk_report_updates,
                                (unsigned int)qmk_modifier,
                                qmk_keycode[0], qmk_keycode[1], qmk_keycode[2],
                                qmk_keycode[3], qmk_keycode[4], qmk_keycode[5]);
    if (length > 0 && tud_cdc_n_ready(0)) {
      tud_cdc_write(message, (uint32_t)length);
      tud_cdc_write_flush();
    }
  }
}
