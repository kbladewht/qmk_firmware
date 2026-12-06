// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "keyboard.h"
#include "ch.h"
#include "pico/stdlib.h"
#include "bootloader.h"
#include "debug.h"
#include "print.h"
#include "timer.h"
#include "ull/c1.h"
#include <stdio.h>
#include <string.h>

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
static uint32_t qmk_setup_preinit_ms;
static char qmk_init_log[4096];
static size_t qmk_init_log_length;
static bool qmk_init_log_overflow;

static void qmk_init_log_append(char const *message) {
    size_t const length = strlen(message);
    if (length >= sizeof(qmk_init_log) - qmk_init_log_length) {
        qmk_init_log_overflow = true;
        return;
    }

    memcpy(qmk_init_log + qmk_init_log_length, message, length);
    qmk_init_log_length += length;
    qmk_init_log[qmk_init_log_length] = '\0';
}

void qmk_pico_init_trace(char const *message) {
    char line[160];
    int const length = snprintf(line, sizeof(line), "[BOOT t=%lu ms] %s",
                                (unsigned long)TIME_I2MS(chVTGetSystemTimeX()), message);
    if (length < 0 || (size_t)length >= sizeof(line)) {
        qmk_init_log_overflow = true;
        return;
    }
    qmk_init_log_append(line);
}

void keyboard_pre_init_kb(void) {
    set_sys_clock_khz(120000, true);
    qmk_setup_preinit_ms = (uint32_t)TIME_I2MS(chVTGetSystemTimeX());
    char line[80];
    int const length = snprintf(line, sizeof(line),
                                "[BOOT] keyboard setup/pre-init at %lu ms\n",
                                (unsigned long)qmk_setup_preinit_ms);
    if (length < 0 || (size_t)length >= sizeof(line)) {
        qmk_init_log_overflow = true;
    } else {
        qmk_init_log_append(line);
    }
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
    static bool core1_launch_requested;

    if (!core1_launch_requested) {
        core1_launch_requested = true;
        c1_clock_ready = true;
        uprintf("[BOOT] QMK init trace begin\n%s",
                qmk_init_log_length ? qmk_init_log : "");
        if (qmk_init_log_overflow) {
            uprintf("[BOOT] QMK init trace buffer overflowed\n");
        }
        uprintf("[BOOT] QMK main loop ready at %lu ms\n",
                (unsigned long)TIME_I2MS(chVTGetSystemTimeX()));
        uprintf("[BOOT] launching core1 after QMK initialization\n");
        // rp_core1_start_deferred();
    }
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
