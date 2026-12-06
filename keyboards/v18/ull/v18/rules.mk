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

PIO_USB_COMPAT_HEADER := $(TOP_DIR)/keyboards/v18/ull/v18/pio_usb_chibios_compat.h
PIO_USB_SOURCE_FILES := keyboards/v18/lib/Pico-PIO-USB/src/pio_usb.c
PIO_USB_SOURCE_FILES += keyboards/v18/lib/Pico-PIO-USB/src/pio_usb_host.c
PIO_USB_SOURCE_FILES += keyboards/v18/ull/v18/hcd_pio_usb_v18.c
PIO_USB_HOST_RX_COMPAT_HEADER := $(TOP_DIR)/keyboards/v18/ull/v18/pio_usb_host_rx_compat.h
define PIO_USB_COMPAT_RULE
$(INTERMEDIATE_OUTPUT)/$(patsubst %.c,%.o,$(patsubst ./%,%,$1)): FILE_SPECIFIC_CFLAGS += -include $(PIO_USB_COMPAT_HEADER)
endef
$(foreach src,$(PIO_USB_SOURCE_FILES),$(eval $(call PIO_USB_COMPAT_RULE,$(src))))

$(INTERMEDIATE_OUTPUT)/keyboards/v18/lib/Pico-PIO-USB/src/pio_usb_host.o: FILE_SPECIFIC_CFLAGS += -include $(PIO_USB_HOST_RX_COMPAT_HEADER)

PIO_USB_ACK_LIBRARY_OBJ := $(INTERMEDIATE_OUTPUT)/keyboards/v18/lib/Pico-PIO-USB/src/pio_usb.o
$(PIO_USB_ACK_LIBRARY_OBJ): FILE_SPECIFIC_CFLAGS += -Dpio_usb_bus_receive_packet_and_handshake=pio_usb_bus_receive_packet_and_handshake_library -Dpio_usb_bus_prepare_receive=pio_usb_bus_prepare_receive_library



