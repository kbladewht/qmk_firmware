#include QMK_KEYBOARD_H
#include "../c1.h"
#include "ch.h"
#include "hal.h"
#include "pico/platform.h"
#include "sdk_compat.h"
#include "print.h"
#include "tusb.h"
#include "host/hcd.h"
#include "pio_usb_ll.h"
#include "hardware/clocks.h"
#include "pico/stdlib.h"

extern volatile uint32_t pio_usb_dbg_frame_count;
extern volatile uint32_t v18_pio_usb_attach_events;
extern volatile uint32_t v18_pio_usb_remove_events;
extern volatile uint32_t v18_pio_usb_last_event_rhport;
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
extern volatile uint32_t v18_pio_handshake_count;
extern volatile uint8_t v18_pio_last_handshake;
extern volatile uint8_t v18_pio_last_handshake_first;
extern volatile uint8_t v18_pio_last_handshake_second;
extern volatile uint32_t v18_pio_last_handshake_irq;
extern uint32_t pio_usb_host_get_frame_number(void);

volatile uint32_t v18_c1_boot_stage;
volatile uint32_t v18_c1_status_iterations;

static THD_WORKING_AREA(wa_c1_status, 2048);
static THD_FUNCTION(c1_status, arg) {
    (void)arg;
    uint32_t seen_attach_events = v18_pio_usb_attach_events;
    uint32_t seen_remove_events = v18_pio_usb_remove_events;
    bool line_state_known = false;
    bool previous_connected = false;
    uint32_t status_count = 0;
    uint32_t ep0_pending_since_frame = 0;
    uint16_t ep0_pending_actual_len = 0;
    uint16_t ep0_pending_total_len = 0;
    uint8_t ep0_pending_data_id = 0;
    uint8_t ep0_pending_ep_num = 0;
    while (1) {
        v18_c1_status_iterations++;
        bool const connected = hcd_port_connect_status(1);
        if (!line_state_known || connected != previous_connected) {
            uprintf("[PIO-USB] line state: %s\n", connected ? "connected" : "disconnected");
            previous_connected = connected;
            line_state_known = true;
        }
        if (v18_pio_usb_attach_events != seen_attach_events) {
            seen_attach_events = v18_pio_usb_attach_events;
            uprintf("[BOOT] PIO-USB attach at %lu ms rhport=%lu\n",
                    (unsigned long)TIME_I2MS(chVTGetSystemTimeX()),
                    (unsigned long)v18_pio_usb_last_event_rhport);
        }
        if (v18_pio_usb_remove_events != seen_remove_events) {
            seen_remove_events = v18_pio_usb_remove_events;
            uprintf("[BOOT] PIO-USB remove at %lu ms rhport=%lu\n",
                    (unsigned long)TIME_I2MS(chVTGetSystemTimeX()),
                    (unsigned long)v18_pio_usb_last_event_rhport);
        }

        endpoint_t *pending_ep0 = NULL;
        if (connected && !tuh_mounted(1)) {
            for (uint8_t ep_idx = 0; ep_idx < PIO_USB_EP_POOL_CNT; ep_idx++) {
                endpoint_t *ep = PIO_USB_ENDPOINT(ep_idx);
                if (ep->root_idx == 0 && ep->dev_addr == 0 && ep->size &&
                    (ep->ep_num & 0x7f) == 0 && ep->has_transfer) {
                    pending_ep0 = ep;
                    break;
                }
            }
        }

        if (pending_ep0 == NULL) {
            ep0_pending_since_frame = 0;
        } else {
            uint32_t const frame = pio_usb_host_get_frame_number();
            if (ep0_pending_since_frame == 0 ||
                ep0_pending_ep_num != pending_ep0->ep_num ||
                ep0_pending_data_id != pending_ep0->data_id ||
                ep0_pending_actual_len != pending_ep0->actual_len ||
                ep0_pending_total_len != pending_ep0->total_len) {
                ep0_pending_since_frame = frame;
                ep0_pending_ep_num = pending_ep0->ep_num;
                ep0_pending_data_id = pending_ep0->data_id;
                ep0_pending_actual_len = pending_ep0->actual_len;
                ep0_pending_total_len = pending_ep0->total_len;
            } else if ((uint32_t)(frame - ep0_pending_since_frame) >= 5000) {
                if (hcd_edpt_abort_xfer(1, 0, pending_ep0->ep_num)) {
                    uprintf("[HOST] EP0 timeout ep=%02x id=%u len=%u/%u; abort\n",
                            (unsigned int)pending_ep0->ep_num,
                            (unsigned int)pending_ep0->data_id,
                            (unsigned int)pending_ep0->actual_len,
                            (unsigned int)pending_ep0->total_len);
                    hcd_event_xfer_complete(0, pending_ep0->ep_num,
                                            pending_ep0->actual_len,
                                            XFER_RESULT_FAILED, false);
                }
                ep0_pending_since_frame = frame;
            }
        }

        status_count++;
        if (status_count < 2) {
            chThdSleepMilliseconds(1000);
            continue;
        }
        status_count = 0;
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
        uprintf("[HOST] mounted=%u hid=%u proto=%u timer=%lu host_frame=%lu\n",
                (unsigned int)tuh_mounted(1),
                (unsigned int)hid_count,
                (unsigned int)(hid_count ? tuh_hid_interface_protocol(1, 0) : 0xff),
                (unsigned long)pio_usb_dbg_frame_count,
                (unsigned long)pio_usb_host_get_frame_number());
        uprintf("[HOST] ctrl=%lu/%lu\n",
                (unsigned long)v18_usbh_control_success,
                (unsigned long)v18_usbh_control_fail);
        uprintf("[HOST] lastctrl req=%02x stage=%u result=%u len=%lu\n",
                (unsigned int)v18_usbh_last_control_request,
                (unsigned int)v18_usbh_last_control_stage,
                (unsigned int)v18_usbh_last_control_result,
                (unsigned long)v18_usbh_last_control_length);
        uprintf("[HOST] handshake n=%lu pid=%02x bytes=%02x:%02x irq=%08lx\n",
                (unsigned long)v18_pio_handshake_count,
                (unsigned int)v18_pio_last_handshake,
                (unsigned int)v18_pio_last_handshake_first,
                (unsigned int)v18_pio_last_handshake_second,
                (unsigned long)v18_pio_last_handshake_irq);
        for (uint8_t ep_idx = 0; ep_idx < PIO_USB_EP_POOL_CNT; ep_idx++) {
            endpoint_t *ep = PIO_USB_ENDPOINT(ep_idx);
            if (ep->root_idx == 0 && ep->dev_addr == 0 && ep->size &&
                (ep->ep_num & 0x7f) == 0) {
                uprintf("[HOST] ep0 tx=%u id=%02x size=%u active=%u started=%u fail=%u len=%u/%u\n",
                        (unsigned int)ep->is_tx,
                        (unsigned int)ep->data_id,
                        (unsigned int)ep->size,
                        (unsigned int)ep->has_transfer,
                        (unsigned int)ep->transfer_started,
                        (unsigned int)ep->failed_count,
                        (unsigned int)ep->actual_len,
                        (unsigned int)ep->total_len);
                break;
            }
        }
        chThdSleepMilliseconds(1000);
    }
}

void c1_main(void) {
    v18_c1_boot_stage = 1;
    chSysWaitSystemState(ch_sys_running);
    v18_c1_boot_stage = 2;
    chInstanceObjectInit(&ch1, &ch_core1_cfg);
    chSysUnlock();
    v18_c1_boot_stage = 3;

    chThdSleepMilliseconds(10);
    while (!c1_clock_ready) {
        chThdSleepMilliseconds(1);
    }
    v18_c1_boot_stage = 4;

    clock_set_reported_hz(clk_sys, RP_CLK_SYS_FREQ);

    rp_peripheral_unreset(RESETS_ALLREG_PIO0);
    rp_peripheral_unreset(RESETS_ALLREG_PIO1);
    rp_peripheral_unreset(RESETS_ALLREG_DMA);

    uprintf("[V18] sysclk=%lu\n", (unsigned long)clock_get_hz(clk_sys));
    uprintf("[BOOT] core1 Host start at %lu ms\n",
            (unsigned long)TIME_I2MS(chVTGetSystemTimeX()));
    c1_usbh();
    v18_c1_boot_stage = 5;
    uprintf("[V18] c1_usbh end\n");

    chThdCreateStatic(wa_c1_status, sizeof(wa_c1_status), NORMALPRIO + 2, c1_status, NULL);
    v18_c1_boot_stage = 6;

    while (1) {
        c1_main_task();
    }
}
