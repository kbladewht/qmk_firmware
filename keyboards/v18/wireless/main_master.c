#include <ch.h>
#include <hal.h>
#include <string.h>

#include "usb_main.h"

#include "uart.h"
#include "report.h"
#include "main_master.h"
#    include "outputselect.h"
#    include "actionuart.h"
#include "3m.h"



extern uint8_t get_macroRecordMode(void);

void send_extra_qf(report_extra_t *report) {
    // uint8_t doutput = where_to_send();
    xprintf("send_extra_qf is%x", report->usage);

  // uint8_t doutput = where_to_send();
    uint8_t doutput = get_curr_ram_channel();
   if (doutput !=0) {//not usb mode
        // print_bin(report);

        uint8_t data[2];
        data[0] = (uint8_t)(report->usage >> 8 & 0xFF);
        data[1] = (uint8_t)(report->usage & 0xFF);
        xprintf(" data[0] is %x \n", data[0]); // FD 0b e9 00 ff
        xprintf(" data[1] is %x \n", data[1]); // 00 00 00 00 00

        uart_write(0xFD);

        xprintf(" report_id is %x \n", report->report_id);
        if (report->report_id == REPORT_ID_CONSUMER) {
            //  xprintf(" 22222 ");
            uart_write(MUL_MEDIA);
        }

        if (report->report_id == REPORT_ID_SYSTEM) {
            uart_write(KB_SYSTEM);
        }

        uart_write(data[1]);
        uart_write(data[0]);
        uart_write(0xFF);
    } else {
        if (USB_DRIVER.state != USB_ACTIVE) {
            usbWakeupHost(&USB_DRIVER);
            restart_usb_driver(&USB_DRIVER);
            return;
        }

        send_extra(report);
    }
}

void raw_hid_send_qf(uint8_t *data, uint8_t length) {
    xprintf("raw_hid_send_qf start");
    uart_write(0xFD);
    uart_write(0x0D);
    uart_transmit(data, 32);
    uart_write(0xFF);
    xprintf("raw_hid_send_qf end");
}

extern report_keyboard_t *get_qf_m_array(void);
extern void               keyboard_report_to_string_oled(report_keyboard_t *report);
extern void               write_to_queue_log(uint8_t report);

extern uint32_t get_kb_lock_status(void);

void send_keyboard_qf(report_keyboard_t *report) {
    //xprintf("lock status is %ld \n", get_kb_lock_status());

    // if (get_kb_lock_status() == 1) {
    //     xprintf("lock status is 1, return \n");
    //     return;
    // }

    // uint8_t doutput = where_to_send();
    uint8_t doutput = get_curr_ram_channel();
    // doutput=3;

    if (doutput !=0) {//not usb mode
        writeHighPinOut(WK_PIN);
        xprintf("send in ble mode v5..\n");//FD 0b e9 00 ff
        uart_write(0xFD);
        uart_write(0x00);
        uart_write(report->mods);
        uart_write(report->reserved);
        uart_transmit(report->keys, 6);
        uart_write(0xFF);
    } else {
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
        writeLowPinOut(WK_PIN);
    }

    //  xprintf(" %d ",report->keys[0]);//FD 0b e9 00 ff
    //  xprintf(" %x ",report->keys[1]);//FD 0b e9 00 ff
    //  xprintf(" %x ",report->keys[2]);//FD 0b e9 00 ff
    //  xprintf(" %x ",report->keys[3]);//FD 0b e9 00 ff
    //  xprintf(" %x ",report->keys[4]);//FD 0b e9 00 ff
    //  xprintf(" %x \n",report->keys[5]);//FD 0b e9 00 ff

}

void send_system_qf(uint16_t report) {
// #if defined(UARTENABLE)
     uint8_t doutput = get_curr_ram_channel();
 xprintf(" 11111 system put is%x", report);
    if (doutput !=0) {//not usb mode
        xprintf(" report is %x \n", report);
        uint8_t data[2];
        data[0] = (uint8_t)(report >> 8 & 0xFF);
        data[1] = (uint8_t)(report & 0xFF);
        xprintf(" data[0] is %x \n", data[0]); // FD 0b e9 00 ff
        xprintf(" data[1] is %x \n", data[1]); // 00 00 00 00 00

        uart_write(0xFD);
        uart_write(KB_SYSTEM);

        uart_write(data[1]);
        uart_write(data[0]);
        uart_write(0xFF);
    } else {
         xprintf(" 2222  usb system put is%x", report);
        send_system(report);
    }

}

void send_battery(u8 report) {
     uint8_t doutput = get_curr_ram_channel();

    if (doutput !=0) {//not usb mode
        xprintf(" battery value is %x \n", report);

        uart_write(0xFD);
        uart_write(KB_BATTERY);

        uart_write(report);
        uart_write(0x00);
        uart_write(0xFF);
    }
}

void bluetooth_send_keyboard(report_keyboard_t *report) {
    uart_write(0xFD);
    uart_write(0x00);
    uart_write(report->mods);
    uart_write(report->reserved);
    uart_transmit(report->keys, 6);
    uart_write(0xFF);
}
//11 个字节固定长度
void qf_uart_send_mouse(report_mouse_t *report){
    uart_write(0xFD);           // 起始字节
    uart_write(MOURSE_NR);      // 类型标识符，例如 0x11 mouse
    uart_write(0x00);           // 填充字节 0
    uart_write(0x02);           // 填充字节 1
    uart_write(REPORT_ID_MOUSE);           // report ID report_mouse_t
    uart_write(report->buttons);
    uart_write(report->x);
    uart_write(report->y);
    uart_write(report->v);
    uart_write(report->h);
    uart_write(0xFF);           // 结束字节
}
//提前check usb
#include "tusb.h"
#include "device/usbd.h"
void pre_check_usb_status(void){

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

uint32_t count_m=0;

void send_mouse_qf(report_mouse_t *report) {
count_m++;
    uint8_t doutput = get_curr_ram_channel();

    if (doutput !=0) {//not usb mode
        xprintf(" send_mouse BLE ");//FD 0b e9 00 ff
        uprintf(" test BLE ");//FD 0b e9 00 ff
        qf_uart_send_mouse(report);
        return;
    }
    if(count_m %100 ==0){
    xprintf(" send_mouse USB %d \n ",doutput);//FD 0b e9 00 ff
    }
    pre_check_usb_status();
    send_mouse(report);

}
