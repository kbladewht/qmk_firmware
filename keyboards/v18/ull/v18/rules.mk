CUSTOM_MATRIX = lite
POINTING_DEVICE_DRIVER = custom

# UART_DRIVER_REQUIRED = yes
# SERIAL_ENABLE = yes
# SERIAL_DRIVER = vendor
# SERIAL_DRIVER = usart
# OLED_DRIVER = custom

CHIBIOS_SMP = TRUE
CRT0_EXTRA_CORES_NUMBER = 1
OPT_DEFS += -DCRT0_EXTRA_CORES_NUMBER=1
OPT_DEFS += -DV18_TUSB_ISR_LOCKS

SRC += keyboards/v18/ull/v18/c1_main.c
SRC += keyboards/v18/ull/v18/pio_usb_ack_override.c

PIO_USB_COMPAT_HEADER := $(TOP_DIR)/keyboards/v18/ull/v18/pio_usb_chibios_compat.h
PIO_USB_SOURCE_FILES := $(wildcard keyboards/v18/lib/Pico-PIO-USB/src/*.c)
PIO_USB_SOURCE_FILES += $(wildcard keyboards/v18/lib/tinyusb/src/portable/raspberrypi/pio_usb/*.c)
define PIO_USB_COMPAT_RULE
$(INTERMEDIATE_OUTPUT)/$(patsubst %.c,%.o,$(patsubst ./%,%,$1)): FILE_SPECIFIC_CFLAGS += -include $(PIO_USB_COMPAT_HEADER)
endef
$(foreach src,$(PIO_USB_SOURCE_FILES),$(eval $(call PIO_USB_COMPAT_RULE,$(src))))

$(INTERMEDIATE_OUTPUT)/keyboards/v18/lib/Pico-PIO-USB/src/pio_usb.o: FILE_SPECIFIC_CFLAGS += -Dpio_usb_bus_receive_packet_and_handshake=pio_usb_bus_receive_packet_and_handshake_library



