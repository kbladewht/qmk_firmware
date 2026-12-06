// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "c1.h"
#include "ch.h"
#include "hal.h"
#include "v18/sdk_compat.h"
#include "tusb.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "pico/time.h"
#include "pico/stdio.h"

// QMK uses ChibiOS stdio; the Pico stdio backend is not linked.
__attribute__((weak)) void stdio_flush(void) {
}

static alarm_pool_t *const dummy_alarm_pool = (alarm_pool_t *)1;
static repeating_timer_t * volatile active_timer;
static bool host_alarm_bound;
static systime_t host_alarm_deadline;

volatile uint32_t v18_tuh_task_polls;
volatile uint32_t pio_usb_dbg_frame_count;

static void host_alarm_cb(unsigned alarm) {
    (void)alarm;
    repeating_timer_t *timer = active_timer;
    if (timer == NULL) {
        return;
    }

    pio_usb_dbg_frame_count++;
    if (timer->callback(timer)) {
        host_alarm_deadline += 1000;
        stSetAlarmN(2, host_alarm_deadline);
    } else {
        timer->alarm_id = 0;
        active_timer = NULL;
    }
}

alarm_pool_t *alarm_pool_get_default(void) {
    return dummy_alarm_pool;
}

alarm_pool_t *alarm_pool_create(uint hardware_alarm_num, uint max_timers) {
    (void)hardware_alarm_num;
    (void)max_timers;
    return dummy_alarm_pool;
}

bool alarm_pool_add_repeating_timer_us(alarm_pool_t *pool, int64_t delay_us,
                                       repeating_timer_callback_t callback,
                                       void *user_data, repeating_timer_t *out) {
    if (pool != dummy_alarm_pool || delay_us != -1000 || callback == NULL ||
        out == NULL || active_timer != NULL) {
        return false;
    }

    if (!host_alarm_bound) {
        stBindAlarmN(2);
        stSetCallback(2, host_alarm_cb);
        host_alarm_bound = true;
    }

    out->pool = pool;
    out->callback = callback;
    out->delay_us = delay_us;
    out->user_data = user_data;
    out->alarm_id = 1;
    active_timer = out;
    host_alarm_deadline = stGetCounter() + 1000;
    stStartAlarmN(2, host_alarm_deadline);
    return true;
}

bool cancel_repeating_timer(repeating_timer_t *timer) {
    if (timer == NULL || timer != active_timer) {
        return false;
    }

    if (host_alarm_bound && stIsAlarmActiveN(2)) {
        stStopAlarmN(2);
    }
    timer->alarm_id = 0;
    active_timer = NULL;
    return true;
}

// Initialize USB host stack on core1, identical to the official example.
void c1_usbh(void) {
    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
    pio_cfg.pio_rx_num = 1;
    pio_cfg.sm_rx = 0;
    pio_cfg.sm_eop = 1;

    tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);
    tuh_init(1);
}

// USB host stack main task
void c1_main_task(void) {
    v18_tuh_task_polls++;
    tuh_task();
}
