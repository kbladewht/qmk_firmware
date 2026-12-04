#include "qmk_hooks.h"

#include "tusb.h"

__attribute__((weak)) void keyboard_pre_init_kb(void) {}
__attribute__((weak)) void keyboard_init_kb(void) {}
__attribute__((weak)) void keyboard_post_init_kb(void) {}
__attribute__((weak)) void keyboard_task_kb(void) {}
__attribute__((weak)) void housekeeping_task_kb(void) {}

static void qmk_hooks_log(char const *message) {
  if (tud_cdc_n_ready(0)) {
    tud_cdc_write_str(message);
    tud_cdc_write_flush();
  }
}

void qmk_hooks_init(void) {
  qmk_hooks_log("[QMK-HOOK] init\r\n");
  keyboard_pre_init_kb();
  keyboard_init_kb();
  keyboard_post_init_kb();
}

void qmk_hooks_task(void) {
  keyboard_task_kb();
  housekeeping_task_kb();
}
