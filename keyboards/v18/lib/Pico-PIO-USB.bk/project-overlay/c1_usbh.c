// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "c1.h"
#include "ch.h"
#include "tusb.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "pico/time.h"
#include "pico/stdio.h"

// QMK uses ChibiOS stdio; the Pico stdio backend is not linked.
__attribute__((weak)) void stdio_flush(void) {
}

static alarm_pool_t *const dummy_alarm_pool = (alarm_pool_t *)1;
static virtual_timer_t host_timer;
static repeating_timer_t * volatile active_timer;
static bool host_timer_initialized;

volatile uint32_t v18_tuh_task_polls;
extern volatile uint32_t pio_usb_dbg_frame_count;

static void host_timer_cb(virtual_timer_t *vt, void *arg) {
    repeating_timer_t *timer = arg;
    pio_usb_dbg_frame_count++;
    if (timer->callback(timer)) {
        return;
    }

    timer->alarm_id = 0;
    active_timer = NULL;
    chVTResetI(vt);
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

    if (!host_timer_initialized) {
        chVTObjectInit(&host_timer);
        host_timer_initialized = true;
    }

    out->pool = pool;
    out->callback = callback;
    out->delay_us = delay_us;
    out->user_data = user_data;
    out->alarm_id = 1;
    active_timer = out;
    chVTSetContinuous(&host_timer, TIME_MS2I(1), host_timer_cb, out);
    return true;
}

bool cancel_repeating_timer(repeating_timer_t *timer) {
    if (timer == NULL || timer != active_timer) {
        return false;
    }

    chVTReset(&host_timer);
    timer->alarm_id = 0;
    active_timer = NULL;
    return true;
}

uint32_t pio_usb_host_get_frame_number(void) {
    return to_ms_since_boot(get_absolute_time());
}

bool pio_usb_host_endpoint_abort_transfer(uint8_t root_idx,
                                          uint8_t device_address,
                                          uint8_t endpoint_address) {
    bool const is_control = (endpoint_address & 0x7f) == 0;

    for (int i = 0; i < PIO_USB_EP_POOL_CNT; i++) {
        endpoint_t *ep = PIO_USB_ENDPOINT(i);
        bool const endpoint_matches =
            ep->ep_num == endpoint_address ||
            (is_control && (ep->ep_num & 0x7f) == 0);

        if (ep->size == 0 || ep->root_idx != root_idx ||
            ep->dev_addr != device_address || !endpoint_matches ||
            !ep->has_transfer) {
            continue;
        }

        ep->has_transfer = false;
        ep->app_buf      = NULL;
        ep->total_len    = 0;
        ep->actual_len   = 0;
        return true;
    }

    return false;
}

// Initialize USB host stack on core1, identical to the official example.
void c1_usbh(void) {
    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;

    tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);
    tuh_init(1);
}

// USB host stack main task
void c1_main_task(void) {
    v18_tuh_task_polls++;
    tuh_task();
}
