
#include QMK_KEYBOARD_H
#include "c1.h"
#include "ch.h"
#include "hal.h"
#include "uart.h"
#include "pico/platform.h"
#include "hardware/gpio.h"
#include "host/hcd.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"

// 1ms repeat timer for USB frame
extern void pio_usb_host_frame(void);

static virtual_timer_t vt;

static uint32_t next_sof;

static void __no_inline_not_in_flash_func(timer_cb)(virtual_timer_t *_vt, void *_) {
    static bool sync;

    // Adjust frame interval to 1ms
    uint32_t enter_time = st_lld_get_counter();
    if (enter_time >= next_sof) {
        sync = false;
    } else {
        while (st_lld_get_counter() <= next_sof) {
            continue;
        }
    }

    // Start USB frame
    pio_usb_host_frame();

    // Schedule next frame
    if (!sync) {
        sync     = true;
        next_sof = enter_time + 1010;
    } else {
        next_sof += 1000;
    }
}

static uint32_t count22 = 0;

// Main process for core1
#include "rasi_cb.h"
#define TIMEOUT 5000 // 5秒 = 5000毫秒


uint32_t live_count_qf     = 0;
uint32_t live_count_qf_last = 0;

extern volatile uint32_t pio_usb_dbg_frame_count;
extern volatile uint32_t pio_usb_dbg_connect_count;
extern volatile uint32_t pio_usb_dbg_disconnect_count;
extern volatile uint8_t  pio_usb_dbg_line_state;

static THD_WORKING_AREA(wa_c1_heartbeat, 1024);

static THD_FUNCTION(c1_heartbeat, arg) {
    (void)arg;
    uint32_t seq = 0;

    xprintf("[C1#0] heartbeat thread start\n");

    while (true) {
        root_port_t *root = PIO_USB_ROOT_PORT(0);

        xprintf("[C1#%u] alive count=%u fr=%u cn=%u dn=%u ls=%u hcd=%u cfg=%u/%u dp=%u dm=%u dir=%u/%u fn=%u/%u\n",
                (unsigned int)++seq,
                (unsigned int)count22,
                (unsigned int)pio_usb_dbg_frame_count,
                (unsigned int)pio_usb_dbg_connect_count,
                (unsigned int)pio_usb_dbg_disconnect_count,
                (unsigned int)pio_usb_dbg_line_state,
                (unsigned int)hcd_port_connect_status(1),
                (unsigned int)root->pin_dp,
                (unsigned int)root->pin_dm,
                (unsigned int)gpio_get(root->pin_dp),
                (unsigned int)gpio_get(root->pin_dm),
                (unsigned int)gpio_get_dir(root->pin_dp),
                (unsigned int)gpio_get_dir(root->pin_dm),
                (unsigned int)gpio_get_function(root->pin_dp),
                (unsigned int)gpio_get_function(root->pin_dm));
        chThdSleepMilliseconds(5000);
    }
}

static THD_WORKING_AREA(wa_c1_main_task_wrapper, 2048);
uint32_t preTestCnt = 0;
static THD_FUNCTION(c1_main_task_wrapper, arg) {
    static systime_t last_check      = 0;
    static bool      no_device_warned = false;

    while (1) {
        count22++;


        systime_t now = chVTGetSystemTimeX();
        if (chTimeDiffX(last_check, now) >= TIME_MS2I(1000)) {
            last_check = now;

            if (live_count_qf != live_count_qf_last) {
                xprintf("[C1] qf changed %u -> %u\n", (unsigned int)live_count_qf_last, (unsigned int)live_count_qf);
                live_count_qf_last  = live_count_qf;
                no_device_warned = false;
            } else if (count22 > 80000 && !no_device_warned) {
                xprintf("[C1] no device detected, reset disabled\n");
                no_device_warned = true;
            }
        }

        c1_main_task();
        chThdSleepMicroseconds(125);
    }
}
#include "print.h"
// Entry point of core1
void c1_main(void) {
    chSysWaitSystemState(ch_sys_running);
    chInstanceObjectInit(&ch1, &ch_core1_cfg);
    chSysUnlock();
    chThdCreateStatic(wa_c1_heartbeat, sizeof(wa_c1_heartbeat), NORMALPRIO + 2, c1_heartbeat, NULL);
    chThdSleepMilliseconds(100);
    uprintf("Keyboard report\n");

    // USB host stack uses PIO and DMA
    rp_peripheral_unreset(RESETS_ALLREG_PIO0);
    rp_peripheral_unreset(RESETS_ALLREG_PIO1);
    rp_peripheral_unreset(RESETS_ALLREG_DMA);

    // Initialize USB host stack
    uprintf("c1_usbh start\n");
    c1_usbh();
    uprintf("c1_usbh end\n");
    //   uart_init(115200);

    // Start main task
    chThdCreateStatic(wa_c1_main_task_wrapper, sizeof(wa_c1_main_task_wrapper), NORMALPRIO + 1, c1_main_task_wrapper, NULL);
}

// Start 1ms timer
void c1_start_timer(void) {
    uprintf("c1_start_timer start\n");
    chVTObjectInit(&vt);
    chVTSetContinuous(&vt, TIME_MS2I(1), timer_cb, NULL);
    next_sof = st_lld_get_counter() + 1010;
    uprintf("c1_start_timer end\n");
}
