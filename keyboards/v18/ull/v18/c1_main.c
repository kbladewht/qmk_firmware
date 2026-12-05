#include QMK_KEYBOARD_H
#include "../c1.h"
#include "ch.h"
#include "hal.h"
#include "pico/platform.h"
#include "print.h"
#include "tusb.h"
#include "host/hcd.h"
#include "pio_usb_ll.h"
#include "hardware/clocks.h"
#include "pico/stdlib.h"

extern void     pio_usb_host_frame(void);
extern volatile uint32_t pio_usb_dbg_frame_count;
extern volatile uint32_t v18_pio_usb_attach_events;
extern volatile uint32_t v18_pio_usb_remove_events;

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
        uint8_t const hid_count = tuh_hid_instance_count(1);
        uint8_t const protocol = hid_count ? tuh_hid_interface_protocol(1, 0) : 0xff;
        root_port_t *root = PIO_USB_ROOT_PORT(0);
        port_pin_status_t const line_state = pio_usb_bus_get_line_state(root);
        uprintf("[HOST] conn=%u mounted=%u hid=%u proto=%u attach=%lu remove=%lu line=%u root=%u suspended=%u dp=%u dm=%u pins=%u/%u clk=%lu frame=%lu\n",
                (unsigned int)hcd_port_connect_status(1),
                (unsigned int)tuh_mounted(1),
                (unsigned int)hid_count,
                (unsigned int)protocol,
                (unsigned long)v18_pio_usb_attach_events,
                (unsigned long)v18_pio_usb_remove_events,
                (unsigned int)line_state,
                (unsigned int)root->connected,
                (unsigned int)root->suspended,
                (unsigned int)gpio_get(root->pin_dp),
                (unsigned int)gpio_get(root->pin_dm),
                (unsigned int)root->pin_dp,
                (unsigned int)root->pin_dm,
                (unsigned long)clock_get_hz(clk_sys),
                (unsigned long)pio_usb_dbg_frame_count);
        chThdSleepMilliseconds(2000);
    }
}

void c1_main(void) {
    chSysWaitSystemState(ch_sys_running);
    chInstanceObjectInit(&ch1, &ch_core1_cfg);
    chSysUnlock();

    chThdSleepMilliseconds(10);
    while (!c1_clock_ready) {
        chThdSleepMilliseconds(1);
    }

    clock_set_reported_hz(clk_sys, RP_CLK_SYS_FREQ);

    rp_peripheral_unreset(RESETS_ALLREG_PIO0);
    rp_peripheral_unreset(RESETS_ALLREG_PIO1);
    rp_peripheral_unreset(RESETS_ALLREG_DMA);

    uprintf("[V18] sysclk=%lu\n", (unsigned long)clock_get_hz(clk_sys));
    uprintf("[V18] c1_usbh start\n");
    c1_usbh();
    uprintf("[V18] c1_usbh end\n");

    chThdCreateStatic(wa_c1_status, sizeof(wa_c1_status), NORMALPRIO + 2, c1_status, NULL);

    while (1) {
        c1_main_task();
    }
}

void c1_start_timer(void) {
    chVTObjectInit(&vt);
    chVTSetContinuous(&vt, TIME_MS2I(1), timer_cb, NULL);
    next_sof = st_lld_get_counter() + 1010;
}
