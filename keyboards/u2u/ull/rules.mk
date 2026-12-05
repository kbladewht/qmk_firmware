SRC += c1_usbh.c rasi_cb.c
ifneq ($(KEYMAP),core0test)
SRC += c1_main.c
else ifeq ($(KEYBOARD),u2u/ull/v18)
SRC += c1_main.c
endif
CUSTOM_MATRIX = lite
POINTING_DEVICE_DRIVER = custom

# UART_DRIVER_REQUIRED = yes
# SERIAL_ENABLE = yes
# SERIAL_DRIVER = vendor
# # SERIAL_DRIVER = usart
# OLED_DRIVER = custom

OPT_DEFS += -DCRT0_EXTRA_CORES_NUMBER=1






