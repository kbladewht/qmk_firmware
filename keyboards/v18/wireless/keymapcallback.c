#include <stdint.h>
#include QMK_KEYBOARD_H
#include "quantum.h"
#include <stdio.h>
#include "dynamic_keymap.h"
#include "uart.h"
#include "outputselect.h"

#include "hal_pal.h"
#include "actionuart.h"
#include "rp_qf.h"
#include "main_master.h"
#include "usb_util.h"
#include "usb_main.h"
#include "actionuart.h"
#include "matrix.h"
#include "3m.h"
#include "hardware/watchdog.h"
#include <string.h>
#include "cli.h"

extern void switch_channel(EmbeddedCli *cli, char *args, void *context);

uint32_t previousTimeslot = 0;

uint32_t        initModeChannel    = 0;
static uint32_t sleep_timer        = 0;
static uint32_t counterD           = 1;
uint8_t         enable_auto_switch = 1; // 1 means auto switch, 0 means hand switch

void handle_first_second_work(uint32_t elapT) {
    if (initModeChannel == 0 && elapT > 1) {
        // Initialize UART with baud rate of 115200
        uart_init(115200);

        // Call flyInit function
        flyInit();

        // Set initModeChannel to 1
        initModeChannel = 1;
    }
}
const char *mode_strings[] = {
    "USB 0",   // 0
    "BLE 1",   // 1
    "BLE 2",   // 2
    "BLE 3",   // 3
    "Radio 4", // 4
    // 添加更多模式
};
 extern uint8_t arr1[3];
 extern uint8_t arr2[3];
 extern uint8_t arr3[3];
extern void uart_task(void);


extern void mcu_reset(void);
void        matrix_scan_user_qf(void) {
    uart_task();
    uint32_t elapT = timer_elapsed32(sleep_timer) / 1000;
    handle_first_second_work(elapT);
    //   xprintf("xxxxxxx is  %ld,%ld \n",elapT,counterD);
    if (elapT != previousTimeslot) {
        counterD++;

        if (elapT % 5 == 0) {
            // xprintf("USB_DRIVER.state/status %d %d\n",USB_DRIVER.state,USB_DRIVER.status);
            //  uint8_t power_led_status = read_POWER_LED();

            //  xprintf("power_led_status is  %d \n",power_led_status);
            uint8_t curr_mode = get_curr_ram_channel();
            // uint32_t curr_watch_dog_cnt = watchdog_get_count();
            extern uint32_t get_dog_feed_time(void);
            uint32_t        dog_time    = get_dog_feed_time();
            uint32_t        eclipseTime = timer_elapsed(dog_time);
            if (curr_mode < 5) {
                xprintf("Mode is %s, Ticker %ld\n", mode_strings[curr_mode], elapT);
                // xprintf("eclipseTime is %ld\n",  eclipseTime/1000);




            }

            if (eclipseTime / 1000 > 60) {
                mcu_reset();
            }
        }

        previousTimeslot = elapT;
    }
}

bool process_record_user_qf(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        counterD = 1;
    }
    switch (keycode) {
        case BAU_TOG:
            if (record->event.pressed) {
                switch_channel(NULL, "0", NULL); // 切到 USB
            }
            return false;
        case BL_SW_1:
            if (record->event.pressed) {
                // channel_common(CHANNAL_001);
                //  xprintf("0001\n");
                switch_channel(NULL, "1", NULL); // 切到 BLE1s
            }
            return false;
        case BL_SW_2:
            if (record->event.pressed) {
                switch_channel(NULL, "2", NULL); // 切到 BLE1s
            }
            return false;
        case BL_SW_3:
            if (record->event.pressed) {
                switch_channel(NULL, "3", NULL); // 切到 BLE1s
            }
            return false;
        case RADIO:
            if (record->event.pressed) {
                switch_channel(NULL, "4", NULL); // 切到 radio
            }
            return false;
        case KC_BLE_DEL:
            xprintf("KC_BLE_DEL get_curr_ram_channel is %d\n",get_curr_ram_channel());
            //if (get_curr_ram_channel() != 0) {
                if (record->event.pressed) {
                    xprintf("unpair_current_BLE\n");
                    unpair_current_BLE();
                }
            //}
            return false;
        case BL_BLE_DFU://3秒按住触发,无线进入DFU 升级模式
             xprintf("BL_BLE_DFU trigger..\n");
            extern void go_bl_dfu_ble(void);
            xprintf("Go BL_BLE_DFU \n");
            go_bl_dfu_ble();
            return false;
        default:
            return true;
    }
    return true;
}
extern void set_init_raw(void);
void        board_init_qf(void) {
    // Set HAND_WIRE_DETECT pin as input and low

    setHandWireLow();
    // Call set_init_raw function

    // gpio_set_pin_input_high(B15);
    // set_init_raw();

    // Initialize UART with baud rate of 115200
    uart_init(115200);

    board_init_3m();
}

#ifdef RTT_DEBUG_QF

#    include "rtt_viewer/SEGGER_RTT.h"
extern int8_t sendchar(uint8_t c);
int8_t        sendchar(uint8_t c) {
    SEGGER_RTT_PutChar(0, c);
    return 0;
}

#endif
