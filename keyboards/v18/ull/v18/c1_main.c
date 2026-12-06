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

extern volatile uint32_t pio_usb_dbg_frame_count;
extern volatile uint32_t v18_pio_usb_attach_events;
extern volatile uint32_t v18_pio_usb_remove_events;
extern volatile uint32_t v18_pio_usb_reset_start_events;
extern volatile uint32_t v18_pio_usb_reset_end_events;
extern volatile uint32_t v18_usbh_attach_queued;
extern volatile uint32_t v18_usbh_attach_queue_failures;
extern volatile uint32_t v18_usbh_attach_processed;
extern volatile uint32_t v18_usbh_enum_started;
extern volatile uint8_t v18_usbh_enum_stage;
extern volatile uint32_t v18_tuh_task_polls;
extern volatile uint32_t v18_usbh_control_success;
extern volatile uint32_t v18_usbh_control_fail;
extern volatile uint8_t v18_usbh_last_control_request;
extern volatile uint8_t v18_usbh_last_control_stage;
extern volatile uint8_t v18_usbh_last_control_result;
extern volatile uint32_t v18_usbh_last_control_length;
extern volatile uint32_t v18_pio_setup_calls;
extern volatile uint32_t v18_pio_setup_complete;
extern volatile uint32_t v18_pio_setup_error;
extern volatile uint32_t v18_pio_in_complete;
extern volatile uint32_t v18_pio_in_error;
extern volatile uint32_t v18_pio_out_complete;
extern volatile uint32_t v18_pio_out_error;
extern volatile uint32_t v18_pio_in_rx_count;
extern volatile uint32_t v18_pio_in_rx_fifo_level;
extern volatile uint32_t v18_pio_in_rx_irq;
extern volatile uint32_t v18_pio_in_rx_crc_match;
extern volatile uint8_t v18_pio_in_rx0;
extern volatile uint8_t v18_pio_in_rx1;
extern volatile uint8_t v18_pio_in_rx2;
extern volatile uint8_t v18_pio_in_rx3;
extern volatile uint32_t v18_pio_handshake_rx_count;
extern volatile uint32_t v18_pio_handshake_rx_irq;
extern volatile uint8_t v18_pio_handshake_rx0;
extern volatile uint8_t v18_pio_handshake_rx1;
extern volatile uint32_t v18_pio_setup_tx_irq;
extern volatile uint32_t v18_pio_out_tx_count;
extern volatile uint32_t v18_pio_out_tx_irq;
extern volatile uint8_t v18_pio_out_tx_addr;
extern volatile uint8_t v18_pio_out_tx_ep;
extern volatile uint8_t v18_pio_out_tx_data_id;
extern volatile uint8_t v18_pio_out_tx_len;
extern volatile uint8_t v18_pio_out_tx0;
extern volatile uint8_t v18_pio_out_tx1;
extern volatile uint8_t v18_pio_out_tx2;
extern volatile uint8_t v18_pio_out_tx3;

static THD_WORKING_AREA(wa_c1_status, 2048);
static THD_FUNCTION(c1_status, arg) {
    (void)arg;
    while (1) {
        uint8_t const hid_count = tuh_hid_instance_count(1);
        root_port_t *root = PIO_USB_ROOT_PORT(0);
        uprintf("[HOST] c=%u root=%u s=%u line=%u a=%lu rm=%lu q=%lu/%lu e=%lu n=%lu st=%u r=%lu/%lu t=%lu f=%lu\n",
                (unsigned int)hcd_port_connect_status(1),
                (unsigned int)root->connected,
                (unsigned int)root->suspended,
                (unsigned int)pio_usb_bus_get_line_state(root),
                (unsigned long)v18_pio_usb_attach_events,
                (unsigned long)v18_pio_usb_remove_events,
                (unsigned long)v18_usbh_attach_queued,
                (unsigned long)v18_usbh_attach_queue_failures,
                (unsigned long)v18_usbh_attach_processed,
                (unsigned long)v18_usbh_enum_started,
                (unsigned int)v18_usbh_enum_stage,
                (unsigned long)v18_pio_usb_reset_start_events,
                (unsigned long)v18_pio_usb_reset_end_events,
                (unsigned long)v18_tuh_task_polls,
                (unsigned long)pio_usb_dbg_frame_count);
        uprintf("[HOST] mounted=%u hid=%u frame=%lu\n",
                (unsigned int)tuh_mounted(1),
                (unsigned int)hid_count,
                (unsigned long)pio_usb_dbg_frame_count);
        uprintf("[HOST] ctrl=%lu/%lu setup=%lu ok=%lu err=%lu in=%lu/%lu out=%lu/%lu\n",
                (unsigned long)v18_usbh_control_success,
                (unsigned long)v18_usbh_control_fail,
                (unsigned long)v18_pio_setup_calls,
                (unsigned long)v18_pio_setup_complete,
                (unsigned long)v18_pio_setup_error,
                (unsigned long)v18_pio_in_complete,
                (unsigned long)v18_pio_in_error,
                (unsigned long)v18_pio_out_complete,
                (unsigned long)v18_pio_out_error);
        uprintf("[HOST] lastctrl req=%02x stage=%u result=%u len=%lu\n",
                (unsigned int)v18_usbh_last_control_request,
                (unsigned int)v18_usbh_last_control_stage,
                (unsigned int)v18_usbh_last_control_result,
                (unsigned long)v18_usbh_last_control_length);
        uprintf("[HOST] rx=%lu %02x/%02x irq=%08lx txirq=%08lx\n",
                (unsigned long)v18_pio_handshake_rx_count,
                (unsigned int)v18_pio_handshake_rx0,
                (unsigned int)v18_pio_handshake_rx1,
                (unsigned long)v18_pio_handshake_rx_irq,
                (unsigned long)v18_pio_setup_tx_irq);
        uprintf("[HOST] outtx=%lu addr=%u ep=%02x toggle=%u len=%u bytes=%02x/%02x/%02x/%02x irq=%08lx\n",
                (unsigned long)v18_pio_out_tx_count,
                (unsigned int)v18_pio_out_tx_addr,
                (unsigned int)v18_pio_out_tx_ep,
                (unsigned int)v18_pio_out_tx_data_id,
                (unsigned int)v18_pio_out_tx_len,
                (unsigned int)v18_pio_out_tx0,
                (unsigned int)v18_pio_out_tx1,
                (unsigned int)v18_pio_out_tx2,
                (unsigned int)v18_pio_out_tx3,
                (unsigned long)v18_pio_out_tx_irq);
        uprintf("[HOST] inrx=%lu fifo=%lu %02x/%02x/%02x/%02x crc=%lu irq=%08lx\n",
                (unsigned long)v18_pio_in_rx_count,
                (unsigned long)v18_pio_in_rx_fifo_level,
                (unsigned int)v18_pio_in_rx0,
                (unsigned int)v18_pio_in_rx1,
                (unsigned int)v18_pio_in_rx2,
                (unsigned int)v18_pio_in_rx3,
                (unsigned long)v18_pio_in_rx_crc_match,
                (unsigned long)v18_pio_in_rx_irq);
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
