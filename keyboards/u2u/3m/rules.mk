SRC += c1_main.c c1_usbh.c  rasi_cb.c resetqf.c
CUSTOM_MATRIX = lite
POINTING_DEVICE_DRIVER = custom

# UART_DRIVER_REQUIRED = yes
SERIAL_ENABLE = yes
SERIAL_DRIVER = vendor
# SERIAL_DRIVER = usart
OLED_DRIVER = custom

# CONSOLE_ENABLE = yes
# ...existing code...
ifeq ($(strip $(OLED_ENABLE)),yes)
SRC += oled_driver.c
endif
# ...existing code...
SRC += ringbuffer_rs.c
