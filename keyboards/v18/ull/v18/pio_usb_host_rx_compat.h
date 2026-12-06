#pragma once

#include "pio_usb_ll.h"

static inline void v18_pio_usb_bus_start_receive(const pio_port_t *pp) {
    pp->pio_usb_rx->ctrl |= 1u << pp->sm_rx;
    pp->pio_usb_rx->irq = IRQ_RX_ALL_MASK;
}

#define pio_usb_bus_start_receive(pp) v18_pio_usb_bus_start_receive(pp)
