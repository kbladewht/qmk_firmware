// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "c1.h"
#include "print.h"
#include "tusb.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "pico/time.h"

static alarm_pool_t *dummy_alarm_pool = (alarm_pool_t *)1;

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

// Initialize USB host stack on core1
void c1_usbh(void) {
    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;

    // pio_cfg.pinout = PIO_USB_PINOUT_DMDP;
    #ifdef PIO_USB_PINOUT_QF
        pio_cfg.pinout = PIO_USB_PINOUT_QF;
    #endif
    tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);

    bool const initialized = tuh_init(1);
    root_port_t *root      = PIO_USB_ROOT_PORT(0);

    uprintf("c1_usbh init=%u tuh=%u root=%u dp=%u dm=%u fn=%u/%u dir=%u/%u\n", initialized, tuh_inited(), root->initialized, pio_cfg.pin_dp, root->pin_dm, gpio_get_function(root->pin_dp), gpio_get_function(root->pin_dm), gpio_get_dir(root->pin_dp), gpio_get_dir(root->pin_dm));
}

// USB host stack main task
void c1_main_task(void) {
    tuh_task();
}

// extern void bootloader_jump(void) ;
// #include "raw_hid.h"
// // Keyboard level code can override this to handle custom messages from VIA.
// // See raw_hid_receive() implementation.
// // DO NOT call raw_hid_send() in the override function.
// void raw_hid_receive_kb(uint8_t *data, uint8_t length) {
//     uint8_t *command_id = &(data[0]);
//     //*command_id         = id_unhandled;

//     // NRF_LOG_INFO("data[0] is 3 *************** %d",data[0]);
//     switch (*command_id) {
//         case 0x0B:
//             raw_hid_send(data, length);
//             bootloader_jump();
//             break;

//         default:
//             break;
//     }
// }
