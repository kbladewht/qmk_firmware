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
#include "print.h"
// Initialize USB host stack on core1
void c1_usbh(void) {
    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;

    // pio_cfg.pinout = PIO_USB_PINOUT_DMDP;
    #ifdef PIO_USB_PINOUT_QF
        pio_cfg.pinout = PIO_USB_PINOUT_QF;
    #endif
    tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);

    // pio_usb_configuration_t pio_cfg2 = PIO_USB_DEFAULT_CONFIG;
    // pio_cfg2.pinout = PIO_USB_PINOUT_DPDM;
    // pio_cfg2.pin_dp=0;
    // tuh_configure(1, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg2);

    tuh_init(1);

    //   //// Call pio_usb_host_add_port to use multi port
    const uint8_t pin_dp2 = 0;
    pio_usb_host_add_port(pin_dp2,PIO_USB_PINOUT_DPDM);
    // if (pio_usb_host_add_port(pin_dp2, PIO_USB_PINOUT_DPDM) != 0) {
    //     uprintf("Failed to add root port\n");
    // }

    c1_start_timer();
}

// USB host stack main task
void c1_main_task(void) {
    tuh_task();
}
