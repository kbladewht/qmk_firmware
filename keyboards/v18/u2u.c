// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "keyboard.h"
#include "pico/stdlib.h"
#include "bootloader.h"
#include "debug.h"
#include "print.h"
#include "timer.h"
#include "ull/c1.h"

extern void tusb_print_debug_buffer(void);
extern volatile uint32_t v18_c1_boot_stage;
extern volatile uint32_t v18_c1_status_iterations;
extern volatile uint32_t pio_usb_dbg_frame_count;
extern volatile uint32_t v18_pio_usb_attach_events;
extern volatile uint32_t v18_usbh_enum_started;
extern volatile uint32_t v18_tuh_task_polls;
extern volatile uint32_t v18_usbh_control_success;
extern volatile uint32_t v18_usbh_control_fail;
extern volatile uint8_t v18_usbh_last_control_request;
extern volatile uint8_t v18_usbh_last_control_stage;
extern volatile uint8_t v18_usbh_last_control_result;
extern volatile uint32_t v18_usbh_last_control_length;
// #include "oled_driver.h"

volatile bool c1_clock_ready = false;

void keyboard_pre_init_kb(void) {
    set_sys_clock_khz(120000, true);
    c1_clock_ready = true;
    keyboard_pre_init_user();
}

__attribute__((weak)) void virtser_recv(uint8_t c) {
    if (c == 'b') {
        bootloader_jump();
    } else if (c == 'd') {
        debug_enable = !debug_enable;
        uprintf("Debug %s\n", debug_enable ? "enabled" : "disabled");
    }
}

void keyboard_init_user(void) {
    // init_oled();  // 初始化 OLED
}

void housekeeping_task_user(void) {
    static uint32_t last_heartbeat = 0;
    static uint32_t heartbeat_seq  = 0;

    tusb_print_debug_buffer();

    if (timer_elapsed32(last_heartbeat) >= 10000) {
        last_heartbeat = timer_read32();
        uprintf("[C0#%u] c1=%lu/%lu attach=%lu enum=%lu task=%lu frame=%lu ctrl=%lu/%lu last=%02x:%u:%u:%lu\n",
                (unsigned int)++heartbeat_seq,
                (unsigned long)v18_c1_boot_stage,
                (unsigned long)v18_c1_status_iterations,
                (unsigned long)v18_pio_usb_attach_events,
                (unsigned long)v18_usbh_enum_started,
                (unsigned long)v18_tuh_task_polls,
                (unsigned long)pio_usb_dbg_frame_count,
                (unsigned long)v18_usbh_control_success,
                (unsigned long)v18_usbh_control_fail,
                (unsigned int)v18_usbh_last_control_request,
                (unsigned int)v18_usbh_last_control_stage,
                (unsigned int)v18_usbh_last_control_result,
                (unsigned long)v18_usbh_last_control_length);
    }
}

void __attribute__((noreturn)) panic(const char *fmt, ...) {
    (void)fmt;
    for (;;) {}
}

void __attribute__((noreturn)) panic_unsupported(void) {
    panic("unsupported");
}
