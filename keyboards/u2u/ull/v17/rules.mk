SRC += c1_main.c c1_usbh.c  rasi_cb.c
CUSTOM_MATRIX = lite
POINTING_DEVICE_DRIVER = custom

# UART_DRIVER_REQUIRED = yes
SERIAL_ENABLE = yes
SERIAL_DRIVER = vendor
# SERIAL_DRIVER = usart
OLED_DRIVER = custom

CHIBIOS_SMP = TRUE
CRT0_EXTRA_CORES_NUMBER = 1
OPT_DEFS += -DCRT0_EXTRA_CORES_NUMBER=1

# Avoid boot-time embedded-flash wear leveling: with ChibiOS SMP the EFL
# driver parks core1 before XIP-off and halts if core1 is not parkable yet.
EEPROM_DRIVER = transient
WEAR_LEVELING_DRIVER = none






