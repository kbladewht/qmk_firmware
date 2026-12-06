#pragma once

#include <stdint.h>
#include "hardware/pio.h"
#include "hardware/structs/sio.h"

#if defined(PICO_RP2350)
#define pads_bank0_hw padsbank0_hw
#endif

#define RP2350_IO_BANK0_BASE  (0x40000000u + 0x00028000u)
#define RP2350_PADS_BANK0_BASE (0x40000000u + 0x00038000u)

typedef struct {
    volatile uint32_t STATUS;
    volatile uint32_t CTRL;
} rp2350_iobank_pin_t;

#define RP2350_IO_BANK0 ((rp2350_iobank_pin_t *)RP2350_IO_BANK0_BASE)
#define RP2350_PADS_BANK0 ((volatile uint32_t *)(RP2350_PADS_BANK0_BASE + 0x4u))

#define RP2350_GPIO_FUNCSEL_BITS 0x0000001fu
#define RP2350_GPIO_INOVER_BITS  0x00030000u
#define RP2350_GPIO_INOVER_LSB   16u
#define RP2350_GPIO_OEOVER_BITS  0x0000c000u
#define RP2350_GPIO_OEOVER_LSB   14u
#define RP2350_GPIO_OUT_OVER_BITS 0x00003000u
#define RP2350_GPIO_OUT_OVER_LSB  12u

#define RP2350_PAD_SLEWFAST 0x00000001u
#define RP2350_PAD_PDE      0x00000004u
#define RP2350_PAD_PUE      0x00000008u
#define RP2350_PAD_DRIVE_BITS 0x00000030u
#define RP2350_PAD_DRIVE_LSB  4u
#define RP2350_PAD_IE       0x00000040u
#define RP2350_PAD_OD       0x00000080u
#define RP2350_PAD_ISO      0x00000100u

static __always_inline void rp2350_gpio_set_function(uint pin, uint function) {
    volatile uint32_t *pad = &RP2350_PADS_BANK0[pin];
    *pad = (*pad | RP2350_PAD_IE) & ~RP2350_PAD_OD;

    RP2350_IO_BANK0[pin].CTRL = function & RP2350_GPIO_FUNCSEL_BITS;
    *pad &= ~RP2350_PAD_ISO;
}

static __always_inline uint rp2350_gpio_get_function(uint pin) {
    return RP2350_IO_BANK0[pin].CTRL & RP2350_GPIO_FUNCSEL_BITS;
}

#if PICO_SDK_VERSION_MAJOR < 2 || (PICO_SDK_VERSION_MAJOR == 2 && PICO_SDK_VERSION_MINOR < 1)
static __always_inline void pio_sm_set_jmp_pin(PIO pio, uint sm, uint jmp_pin) {
    pio->sm[sm].execctrl =
        (pio->sm[sm].execctrl & ~PIO_SM0_EXECCTRL_JMP_PIN_BITS) |
        (jmp_pin << PIO_SM0_EXECCTRL_JMP_PIN_LSB);
}
#endif

static __always_inline bool rp2350_gpio_get(uint pin) {
    return (sio_hw->gpio_in & (1u << pin)) != 0;
}

static __always_inline void rp2350_gpio_pull_down(uint pin) {
    volatile uint32_t *pad = &RP2350_PADS_BANK0[pin];
    *pad = (*pad | RP2350_PAD_PDE | RP2350_PAD_IE) & ~RP2350_PAD_PUE;
}

static __always_inline void rp2350_gpio_set_slew_rate(uint pin, uint slew) {
    volatile uint32_t *pad = &RP2350_PADS_BANK0[pin];
    if (slew) {
        *pad |= RP2350_PAD_SLEWFAST;
    } else {
        *pad &= ~RP2350_PAD_SLEWFAST;
    }
}

static __always_inline void rp2350_gpio_set_drive_strength(uint pin, uint drive) {
    volatile uint32_t *pad = &RP2350_PADS_BANK0[pin];
    *pad = (*pad & ~RP2350_PAD_DRIVE_BITS) | ((drive << RP2350_PAD_DRIVE_LSB) & RP2350_PAD_DRIVE_BITS);
}

static __always_inline void rp2350_gpio_set_inover(uint pin, uint override_value) {
    volatile uint32_t *ctrl = &RP2350_IO_BANK0[pin].CTRL;
    *ctrl = (*ctrl & ~RP2350_GPIO_INOVER_BITS) | ((override_value << RP2350_GPIO_INOVER_LSB) & RP2350_GPIO_INOVER_BITS);
}

static __always_inline void rp2350_gpio_set_outover(uint pin, uint override_value) {
    volatile uint32_t *ctrl = &RP2350_IO_BANK0[pin].CTRL;
    *ctrl = (*ctrl & ~RP2350_GPIO_OUT_OVER_BITS) | ((override_value << RP2350_GPIO_OUT_OVER_LSB) & RP2350_GPIO_OUT_OVER_BITS);
}

static __always_inline void rp2350_gpio_set_oeover(uint pin, uint override_value) {
    volatile uint32_t *ctrl = &RP2350_IO_BANK0[pin].CTRL;
    *ctrl = (*ctrl & ~RP2350_GPIO_OEOVER_BITS) | ((override_value << RP2350_GPIO_OEOVER_LSB) & RP2350_GPIO_OEOVER_BITS);
}

#define gpio_set_function(pin, function) rp2350_gpio_set_function((pin), (function))
#define gpio_get_function(pin) rp2350_gpio_get_function(pin)
#define gpio_get(pin) rp2350_gpio_get(pin)
#define gpio_pull_down(pin) rp2350_gpio_pull_down(pin)
#define gpio_set_slew_rate(pin, slew) rp2350_gpio_set_slew_rate((pin), (slew))
#define gpio_set_drive_strength(pin, drive) rp2350_gpio_set_drive_strength((pin), (drive))
#define gpio_set_inover(pin, override_value) rp2350_gpio_set_inover((pin), (override_value))
#define gpio_set_outover(pin, override_value) rp2350_gpio_set_outover((pin), (override_value))
#define gpio_set_oeover(pin, override_value) rp2350_gpio_set_oeover((pin), (override_value))
#define pio_gpio_init(pio, pin) rp2350_gpio_set_function((pin), (pio) == pio1 ? 7u : 6u)

// 0.5.3 renamed TX programs from speed-based (fs/ls) to pinout-based
// (dpdm/dmdp). Our 0.5.2-based core still uses the old names.
#define usb_tx_fs_program usb_tx_dpdm_program
#define usb_tx_fs_program_get_default_config usb_tx_dpdm_program_get_default_config
#define usb_tx_fs_IRQ_COMP usb_tx_dpdm_IRQ_COMP
#define usb_tx_fs_IRQ_EOP usb_tx_dpdm_IRQ_EOP
#define usb_tx_fs_wrap_target usb_tx_dpdm_wrap_target
#define usb_tx_fs_wrap usb_tx_dpdm_wrap
#define usb_tx_fs_pre_program usb_tx_pre_dpdm_program
#define usb_tx_fs_pre_program_get_default_config usb_tx_pre_dpdm_program_get_default_config
#define usb_tx_fs_pre_IRQ_COMP usb_tx_pre_dpdm_IRQ_COMP
#define usb_tx_fs_pre_IRQ_EOP usb_tx_pre_dpdm_IRQ_EOP
#define usb_tx_fs_pre_wrap_target usb_tx_pre_dpdm_wrap_target
#define usb_tx_fs_pre_wrap usb_tx_pre_dpdm_wrap
#define usb_tx_ls_program usb_tx_dmdp_program
#define usb_tx_ls_program_get_default_config usb_tx_dmdp_program_get_default_config
#define usb_tx_ls_IRQ_COMP usb_tx_dmdp_IRQ_COMP
#define usb_tx_ls_IRQ_EOP usb_tx_dmdp_IRQ_EOP
#define usb_tx_ls_wrap_target usb_tx_dmdp_wrap_target
#define usb_tx_ls_wrap usb_tx_dmdp_wrap

#if PICO_SDK_VERSION_MAJOR < 2 || (PICO_SDK_VERSION_MAJOR == 2 && PICO_SDK_VERSION_MINOR < 1)
static_assert(PIO1_BASE - PIO0_BASE == (1u << 20), "hardware layout mismatch");
#define PIO_INSTANCE(instance) ((pio_hw_t *)(PIO0_BASE + (instance) * (1u << 20)))
static __always_inline PIO pio_get_instance(uint instance) {
    return PIO_INSTANCE(instance);
}

#define PIO_NUM(pio) (((uintptr_t)(pio) - PIO0_BASE) >> 20)
#define NUM_PIO_IRQS (2u)
#define PIO_IRQ_NUM(pio, irqn) (PIO0_IRQ_0 + NUM_PIO_IRQS * PIO_NUM(pio) + (irqn))

#endif
