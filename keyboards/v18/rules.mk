SRC += keyboards/v18/matrix.c
SRC += keyboards/v18/u2u.c
SRC += keyboards/v18/tusb_os_custom.c

CUSTOM_MATRIX = lite
POINTING_DEVICE_DRIVER = custom

# SERIAL_ENABLE = yes
# SERIAL_DRIVER = vendor
# OLED_DRIVER = custom

OPT_DEFS += -DCRT0_EXTRA_CORES_NUMBER=1

SRC += keyboards/v18/lib/Pico-PIO-USB/src/pio_usb.c
SRC += keyboards/v18/lib/Pico-PIO-USB/src/pio_usb_host.c
SRC += keyboards/v18/lib/Pico-PIO-USB/src/usb_crc.c
SRC += keyboards/v18/ull/v18/pio_usb_rx_arming_override.c
VPATH += keyboards/v18/lib/Pico-PIO-USB/src

SRC += keyboards/v18/lib/tinyusb/src/tusb.c
SRC += keyboards/v18/lib/tinyusb/src/common/tusb_fifo.c

SRC += keyboards/v18/ull/v18/usbh_v18.c
SRC += keyboards/v18/lib/tinyusb/src/host/hub.c
SRC += keyboards/v18/lib/tinyusb/src/class/hid/hid_host.c
SRC += keyboards/v18/ull/v18/hcd_pio_usb_v18.c
SRC += lib/pico-sdk/src/rp2_common/hardware_dma/dma.c
SRC += lib/pico-sdk/src/rp2_common/pico_multicore/multicore.c
SRC += lib/pico-sdk/src/rp2_common/hardware_irq/irq.c

SRC += lib/pico-sdk/src/host/pico_stdlib/stdlib.c
SRC += lib/pico-sdk/src/rp2_common/hardware_timer/timer.c
SRC += lib/pico-sdk/src/rp2_common/hardware_claim/claim.c
SRC += lib/pico-sdk/src/rp2_common/hardware_gpio/gpio.c
SRC += lib/pico-sdk/src/rp2_common/hardware_pio/pio.c
SRC += lib/pico-sdk/src/rp2_common/hardware_clocks/clocks.c

VPATH += keyboards/v18/lib/tinyusb/src
VPATH += keyboards/v18/lib/tinyusb/src/host
VPATH += lib/pico-sdk/src/rp2_common/hardware_dma/include

VPATH += lib/pico-sdk/src/rp2_common/hardware_irq/include

VPATH += lib/pico-sdk/src/rp2_common/hardware_uart/include
VPATH += lib/pico-sdk/src/rp2_common/pico_stdio/include
VPATH += lib/pico-sdk/src/common/pico_stdlib/include
VPATH += lib/pico-sdk/src/common/pico_time/include
VPATH += lib/pico-sdk/src/common/pico_sync/include
VPATH += lib/pico-sdk/src/common/pico_util/include

VPATH += lib/pico-sdk/src/rp2_common/pico_multicore/include

# Pico-SDK headers needed by Pico-PIO-USB on RP2350.
# Do not add pico_stdio_usb/include here: it shadows our tusb_config.h.
VPATH += lib/pico-sdk/src/rp2_common/hardware_pio/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_clocks/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_gpio/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_sync/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_base/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_claim/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_timer/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_watchdog/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_xosc/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_pll/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_resets/include
VPATH += lib/pico-sdk/src/rp2_common/hardware_vreg/include
VPATH += lib/pico-sdk/src/rp2_common/pico_platform/include
VPATH += lib/pico-sdk/src/rp2_common/pico_bootrom/include
VPATH += lib/pico-sdk/src/rp2_common/pico_runtime/include
VPATH += lib/pico-sdk/src/common/pico_base/include
VPATH += lib/pico-sdk/src/rp2040/hardware_regs/include
VPATH += lib/pico-sdk/src/rp2040/hardware_structs/include
