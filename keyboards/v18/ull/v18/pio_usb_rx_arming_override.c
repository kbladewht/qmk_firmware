// Copyright 2026 kbladewht
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pio_usb_chibios_compat.h"

#include "hardware/pio.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "pico/time.h"
#include "usb_crc.h"

volatile uint32_t v18_pio_handshake_count;
volatile uint8_t v18_pio_last_handshake;
volatile uint8_t v18_pio_last_handshake_first;
volatile uint8_t v18_pio_last_handshake_second;
volatile uint32_t v18_pio_last_handshake_irq;

void __no_inline_not_in_flash_func(pio_usb_bus_prepare_receive)(
    const pio_port_t *pp) {
    pio_sm_set_enabled(pp->pio_usb_rx, pp->sm_rx, false);
    pio_sm_clear_fifos(pp->pio_usb_rx, pp->sm_rx);
    pio_sm_restart(pp->pio_usb_rx, pp->sm_rx);
    pio_sm_exec(pp->pio_usb_rx, pp->sm_rx, pp->rx_reset_instr);
    pio_sm_exec(pp->pio_usb_rx, pp->sm_rx, pp->rx_reset_instr2);
}

static bool __no_inline_not_in_flash_func(wait_for_rx_start)(
    const pio_port_t *pp) {
    uint32_t const start = get_time_us_32();
    uint32_t const timeout = pp->low_speed ? 12 : 3;
    while (get_time_us_32() - start <= timeout) {
        if ((pp->pio_usb_rx->irq & IRQ_RX_START_MASK) != 0) {
            return true;
        }
    }
    return false;
}

int __no_inline_not_in_flash_func(pio_usb_bus_receive_packet_and_handshake)(
    pio_port_t *pp, uint8_t handshake) {
    if (!wait_for_rx_start(pp)) {
        return -1;
    }

    uint16_t crc = 0xffff;
    uint16_t crc_prev = 0xffff;
    uint16_t crc_prev2 = 0xffff;
    uint16_t crc_receive = 0xffff;
    bool crc_match = false;
    int16_t t = 240;
    uint16_t idx = 0;

    while (t--) {
        if (pio_sm_get_rx_fifo_level(pp->pio_usb_rx, pp->sm_rx)) {
            uint8_t const data = pio_sm_get(pp->pio_usb_rx, pp->sm_rx) >> 24;
            pp->usb_rx_buffer[idx++] = data;
            if (idx == 2) {
                break;
            }
        }
    }

    if (idx != 2) {
        return -1;
    }

    if (handshake == USB_PID_ACK) {
        while ((pp->pio_usb_rx->irq & IRQ_RX_COMP_MASK) == 0) {
            if (pio_sm_get_rx_fifo_level(pp->pio_usb_rx, pp->sm_rx)) {
                uint8_t const data = pio_sm_get(pp->pio_usb_rx, pp->sm_rx) >> 24;
                crc_prev2 = crc_prev;
                crc_prev = crc;
                crc = update_usb_crc16(crc, data);
                if (idx < sizeof(pp->usb_rx_buffer)) {
                    pp->usb_rx_buffer[idx++] = data;
                }
                crc_receive = (crc_receive >> 8) | (data << 8);
                crc_match = ((crc_receive ^ 0xffff) == crc_prev2);
            }
        }

        if (idx >= 4 && crc_match) {
            pio_usb_bus_send_handshake(pp, USB_PID_ACK);
            return idx - 4;
        }
    } else {
        while ((pp->pio_usb_rx->irq & IRQ_RX_COMP_MASK) == 0) {
            continue;
        }
        pio_sm_clear_fifos(pp->pio_usb_rx, pp->sm_rx);
        pio_usb_bus_send_handshake(pp, handshake);
    }

    return -1;
}
