#include <stdint.h>

#include "hardware/watchdog.h"
#include "pico/bootrom.h"
#include "pico/stdlib.h"

uint32_t timer_read32(void);

volatile uint32_t timer_count;

static uint32_t timer_offset;
static uint32_t saved_timer_value;

void timer_init(void) {
  timer_offset = to_ms_since_boot(get_absolute_time());
}

void timer_clear(void) {
  timer_init();
}

void timer_save(void) {
  saved_timer_value = timer_read32();
}

void timer_restore(void) {
  timer_offset = to_ms_since_boot(get_absolute_time()) - saved_timer_value;
}

uint16_t timer_read(void) {
  return (uint16_t) timer_read32();
}

uint32_t timer_read32(void) {
  return to_ms_since_boot(get_absolute_time()) - timer_offset;
}

uint16_t timer_elapsed(uint16_t last) {
  return (uint16_t) (timer_read() - last);
}

uint32_t timer_elapsed32(uint32_t last) {
  return timer_read32() - last;
}

void chThdSleep(uint32_t duration) {
  // RP2350 ChibiOS uses a 1 MHz system tick, so each tick is one microsecond.
  sleep_us(duration);
}

void wait_ms(uint16_t duration) {
  sleep_ms(duration);
}

void wait_us(uint16_t duration) {
  busy_wait_us_32(duration);
}

void bootloader_jump(void) {
  reset_usb_boot(0, 0);
}

void mcu_reset(void) {
  watchdog_reboot(0, 0, 0);
}

void virtser_init(void) {}
