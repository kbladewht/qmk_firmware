// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "c1.h"
#include "tusb.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "hardware/sync.h"
#include "pico/time.h"

static alarm_pool_t *dummy_alarm_pool = (alarm_pool_t *)1;
volatile uint32_t v18_tuh_task_polls;

alarm_pool_t *alarm_pool_get_default(void) {
    return dummy_alarm_pool;
}

alarm_pool_t *alarm_pool_create(uint num_alarms, uint irq_num) {
    (void)num_alarms;
    (void)irq_num;
    return dummy_alarm_pool;
}

bool alarm_pool_add_repeating_timer_us(alarm_pool_t *pool, int64_t delay_us,
                                       repeating_timer_callback_t callback,
                                       void *user_data, repeating_timer_t *out) {
    (void)pool;
    (void)delay_us;
    (void)callback;
    (void)user_data;
    (void)out;
    c1_start_timer();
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
