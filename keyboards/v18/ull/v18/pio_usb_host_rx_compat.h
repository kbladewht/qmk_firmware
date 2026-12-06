#pragma once

#include "hardware/sync.h"
#include "pio_usb_ll.h"

extern volatile uint32_t v18_pio_handshake_count;
extern volatile uint8_t v18_pio_last_handshake;
extern volatile uint8_t v18_pio_last_handshake_first;
extern volatile uint8_t v18_pio_last_handshake_second;
extern volatile uint32_t v18_pio_last_handshake_irq;

static inline void v18_pio_usb_bus_start_receive(const pio_port_t *pp) {
    pp->pio_usb_rx->ctrl |= 1u << pp->sm_rx;
    pp->pio_usb_rx->irq = IRQ_RX_ALL_MASK;
}

static inline uint8_t v18_pio_usb_bus_wait_handshake(pio_port_t *pp) {
    uint8_t const handshake = pio_usb_bus_wait_handshake(pp);
    v18_pio_handshake_count++;
    v18_pio_last_handshake = handshake;
    v18_pio_last_handshake_first = pp->usb_rx_buffer[0];
    v18_pio_last_handshake_second = pp->usb_rx_buffer[1];
    v18_pio_last_handshake_irq = pp->pio_usb_rx->irq;
    return handshake;
}

static inline void v18_pio_usb_bus_usb_transfer(pio_port_t *pp, uint8_t *data,
                                                uint16_t len) {
    pio_clk_div_t const div =
        pp->low_speed ? pp->clk_div_ls_tx : pp->clk_div_fs_tx;
    uint32_t const turnaround_cycles =
        8u * div.div_int + ((8u * div.div_frac + 255u) / 256u);
    busy_wait_at_least_cycles(turnaround_cycles);
    pio_usb_bus_usb_transfer(pp, data, len);
}

#define pio_usb_bus_start_receive(pp) v18_pio_usb_bus_start_receive(pp)
#define pio_usb_bus_wait_handshake(pp) v18_pio_usb_bus_wait_handshake(pp)
#define pio_usb_bus_usb_transfer(pp, data, len) \
    v18_pio_usb_bus_usb_transfer(pp, data, len)
