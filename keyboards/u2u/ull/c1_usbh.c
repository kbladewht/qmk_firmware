// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include "c1.h"
#include "tusb.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "hardware/sync.h"

// dummy implementation
void alarm_pool_add_repeating_timer_us(void) {}
void alarm_pool_create(void) {}

// Initialize USB host stack on core1
void c1_usbh(void) {
    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;

    // pio_cfg.pinout = PIO_USB_PINOUT_DMDP;
    #ifdef PIO_USB_PINOUT_QF
        pio_cfg.pinout = PIO_USB_PINOUT_QF;
    #endif
    tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);

    tuh_init(1);
    c1_start_timer();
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
