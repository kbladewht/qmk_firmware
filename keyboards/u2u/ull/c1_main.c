#include QMK_KEYBOARD_H
#include "c1.h"
#include "ch.h"
#include "hal.h"
#include "pico/platform.h"
#include "print.h"
#include "tusb.h"
#include "host/hcd.h"
#include "hardware/clocks.h"
#include "pico/stdlib.h"

// 1ms repeat timer for USB frame
extern void     pio_usb_host_frame(void);
extern volatile uint32_t pio_usb_dbg_frame_count;

static virtual_timer_t vt;
static uint32_t        next_sof;

static void __no_inline_not_in_flash_func(timer_cb)(virtual_timer_t *_vt, void *_) {
    static bool sync;

    uint32_t enter_time = st_lld_get_counter();
    if (enter_time >= next_sof) {
        sync = false;
    } else {
        while (st_lld_get_counter() <= next_sof) {
            continue;
        }
    }

    pio_usb_host_frame();

    if (!sync) {
        sync     = true;
        next_sof = enter_time + 1010;
    } else {
        next_sof += 1000;
    }
}

static THD_WORKING_AREA(wa_c1_status, 2048);
static THD_FUNCTION(c1_status, arg) {
    (void)arg;
    while (1) {
        uint8_t hid_count = tuh_hid_instance_count(1);
        uint8_t protocol  = hid_count ? tuh_hid_interface_protocol(1, 0) : 0xff;
        // xprintf("[QMK-HOST] conn=%u mounted=%u hid=%u proto=%u sof=%u clk=%u\n",
        //         (unsigned int)hcd_port_connect_status(1),
        //         (unsigned int)tuh_mounted(1),
        //         (unsigned int)hid_count,
        //         (unsigned int)protocol,
        //         (unsigned int)pio_usb_dbg_frame_count,
        //         (unsigned int)clock_get_hz(clk_sys));
        chThdSleepMilliseconds(2000);
    }
}

// Entry point of core1: same order as the official Waveshare host example.
void c1_main(void) {
    chSysWaitSystemState(ch_sys_running);
    chInstanceObjectInit(&ch1, &ch_core1_cfg);
    chSysUnlock();

    chThdSleepMilliseconds(10);
    while (!c1_clock_ready) {
        chThdSleepMilliseconds(1);
    }

    rp_peripheral_unreset(RESETS_ALLREG_PIO0);
    rp_peripheral_unreset(RESETS_ALLREG_PIO1);
    rp_peripheral_unreset(RESETS_ALLREG_DMA);

    uprintf("c1_usbh start\n");
    c1_usbh();
    uprintf("c1_usbh end\n");

    chThdCreateStatic(wa_c1_status, sizeof(wa_c1_status), NORMALPRIO + 2, c1_status, NULL);

    while (1) {
        c1_main_task();
    }
}

// Start 1ms timer
void c1_start_timer(void) {
    chVTObjectInit(&vt);
    chVTSetContinuous(&vt, TIME_MS2I(1), timer_cb, NULL);
    next_sof = st_lld_get_counter() + 1010;
}
