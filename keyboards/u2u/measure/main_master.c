#include <ch.h>
#include <hal.h>
#include <string.h>

#include "usb_main.h"

#include "uart.h"
#include "report.h"
#include "main_master.h"
#include "actionuart.h"

void send_extra_qf(report_extra_t *report) {
    // uint8_t doutput = where_to_send();
    xprintf("send_extra_qf is%x", report->usage);

    if (USB_DRIVER.state != USB_ACTIVE) {
        usbWakeupHost(&USB_DRIVER);
        restart_usb_driver(&USB_DRIVER);
        return;
    }

    send_extra(report);
}

void send_keyboard_qf(report_keyboard_t *report) {
    if (USB_DRIVER.state == USB_SUSPENDED) {
        if (suspend_wakeup_condition()) {
            usbWakeupHost(&USB_DRIVER);
            restart_usb_driver(&USB_DRIVER);
        }
    }
    if (USB_DRIVER.state != USB_ACTIVE) {
        usbWakeupHost(&USB_DRIVER);
        restart_usb_driver(&USB_DRIVER);
        return;
    }

    send_keyboard(report);

    xprintf(" %d ", report->keys[0]);   // FD 0b e9 00 ff
    xprintf(" %x ", report->keys[1]);   // FD 0b e9 00 ff
    xprintf(" %x ", report->keys[2]);   // FD 0b e9 00 ff
    xprintf(" %x ", report->keys[3]);   // FD 0b e9 00 ff
    xprintf(" %x ", report->keys[4]);   // FD 0b e9 00 ff
    xprintf(" %x \n", report->keys[5]); // FD 0b e9 00 ff
}

void send_system_qf(uint16_t report) {
    // #if defined(UARTENABLE)

    xprintf(" 2222  usb system put is%x", report);
    send_system(report);
}
// 提前check usb
#include "tusb.h"
#include "device/usbd.h"
void pre_check_usb_status(void) {
    if (USB_DRIVER.state == USB_SUSPENDED) {
        if (suspend_wakeup_condition()) {
            usbWakeupHost(&USB_DRIVER);
            restart_usb_driver(&USB_DRIVER);
        }
    }
    if (USB_DRIVER.state != USB_ACTIVE) {
        usbWakeupHost(&USB_DRIVER);
        restart_usb_driver(&USB_DRIVER);
        return;
    }
}

uint32_t count_m = 0;

void send_mouse_qf(report_mouse_t *report) {
    count_m++;

    if (count_m % 100 == 0) {
        xprintf(" send_mouse USB %ld \n ", count_m); // FD 0b e9 00 ff
    }
    pre_check_usb_status();
    send_mouse(report);
}
