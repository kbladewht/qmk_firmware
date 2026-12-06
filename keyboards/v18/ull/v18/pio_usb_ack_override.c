// Copyright 2026 kbladewht
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pio_usb_chibios_compat.h"

#include "hardware/pio.h"
#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "usb_crc.h"
#include "usb_rx.pio.h"

extern volatile uint32_t v18_pio_in_rx_count;
extern volatile uint32_t v18_pio_in_rx_fifo_level;
extern volatile uint32_t v18_pio_in_rx_irq;
extern volatile uint32_t v18_pio_in_rx_crc_match;
extern volatile uint8_t v18_pio_in_rx0;
extern volatile uint8_t v18_pio_in_rx1;
extern volatile uint8_t v18_pio_in_rx2;
extern volatile uint8_t v18_pio_in_rx3;

int __no_inline_not_in_flash_func(pio_usb_bus_receive_packet_and_handshake)(
    pio_port_t *pp, uint8_t handshake) {
    uint16_t crc = 0xffff;
    uint16_t crc_prev = 0xffff;
    uint16_t crc_prev2 = 0xffff;
    uint16_t crc_receive = 0xffff;
    uint16_t crc_receive_inverse;
    bool crc_match = false;
    int16_t t = 240;
    uint16_t idx = 0;

    while (t--) {
        if (pio_sm_get_rx_fifo_level(pp->pio_usb_rx, pp->sm_rx)) {
            uint8_t data = pio_sm_get(pp->pio_usb_rx, pp->sm_rx) >> 24;
            pp->usb_rx_buffer[idx++] = data;
            if (idx == 2) {
                break;
            }
        }
    }

    if (t > 0) {
        if (handshake == USB_PID_ACK) {
            while ((pp->pio_usb_rx->irq & IRQ_RX_COMP_MASK) == 0) {
                if (pio_sm_get_rx_fifo_level(pp->pio_usb_rx, pp->sm_rx)) {
                    uint8_t data = pio_sm_get(pp->pio_usb_rx, pp->sm_rx) >> 24;
                    crc_prev2 = crc_prev;
                    crc_prev = crc;
                    crc = update_usb_crc16(crc, data);
                    pp->usb_rx_buffer[idx++] = data;
                    crc_receive = (crc_receive >> 8) | (data << 8);
                    crc_receive_inverse = crc_receive ^ 0xffff;
                    crc_match = (crc_receive_inverse == crc_prev2);
                }
            }

            if (idx >= 4 && crc_match) {
                // ACK before FIFO draining and diagnostic snapshots.
                pio_usb_bus_send_handshake(pp, USB_PID_ACK);

                v18_pio_in_rx_count = idx;
                v18_pio_in_rx_fifo_level =
                    pio_sm_get_rx_fifo_level(pp->pio_usb_rx, pp->sm_rx);
                v18_pio_in_rx_irq = pp->pio_usb_rx->irq;
                v18_pio_in_rx_crc_match = crc_match;
                v18_pio_in_rx0 = pp->usb_rx_buffer[0];
                v18_pio_in_rx1 = pp->usb_rx_buffer[1];
                v18_pio_in_rx2 = pp->usb_rx_buffer[2];
                v18_pio_in_rx3 = pp->usb_rx_buffer[3];
                return idx - 4;
            }

            v18_pio_in_rx_fifo_level =
                pio_sm_get_rx_fifo_level(pp->pio_usb_rx, pp->sm_rx);
            while (pio_sm_get_rx_fifo_level(pp->pio_usb_rx, pp->sm_rx)) {
                uint8_t data = pio_sm_get(pp->pio_usb_rx, pp->sm_rx) >> 24;
                crc_prev2 = crc_prev;
                crc_prev = crc;
                crc = update_usb_crc16(crc, data);
                if (idx < sizeof(pp->usb_rx_buffer)) {
                    pp->usb_rx_buffer[idx++] = data;
                }
                crc_receive = (crc_receive >> 8) | (data << 8);
                crc_receive_inverse = crc_receive ^ 0xffff;
                crc_match = (crc_receive_inverse == crc_prev2);
            }

            v18_pio_in_rx_count = idx;
            v18_pio_in_rx_irq = pp->pio_usb_rx->irq;
            v18_pio_in_rx_crc_match = crc_match;
            v18_pio_in_rx0 = pp->usb_rx_buffer[0];
            v18_pio_in_rx1 = pp->usb_rx_buffer[1];
            v18_pio_in_rx2 = pp->usb_rx_buffer[2];
            v18_pio_in_rx3 = pp->usb_rx_buffer[3];
        } else {
            while ((pp->pio_usb_rx->irq & IRQ_RX_COMP_MASK) == 0) {
                continue;
            }
            pio_sm_clear_fifos(pp->pio_usb_rx, pp->sm_rx);
            pio_usb_bus_send_handshake(pp, handshake);
        }
    } else {
        v18_pio_in_rx_count = idx;
        v18_pio_in_rx_irq = pp->pio_usb_rx->irq;
        v18_pio_in_rx_crc_match = crc_match;
        v18_pio_in_rx0 = pp->usb_rx_buffer[0];
        v18_pio_in_rx1 = pp->usb_rx_buffer[1];
        v18_pio_in_rx2 = pp->usb_rx_buffer[2];
        v18_pio_in_rx3 = pp->usb_rx_buffer[3];
    }

    return -1;
}
