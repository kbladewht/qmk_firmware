
cmake_minimum_required(VERSION 3.13)

if (NOT DEFINED ENV{PICO_SDK_PATH})
  message(FATAL_ERROR "PICO_SDK_PATH must point to the Raspberry Pi Pico SDK")
endif ()

include("$ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake")

project(pio_usb)

# Keep the final 256 KiB for the wear-levelled VIA EEPROM snapshots.
set(PICO_FLASH_SIZE_BYTES "4 * 1024 * 1024 - 256 * 1024")
set(PICO_FLASH_APP_SIZE_BYTES 0x3C0000)

pico_sdk_init()

set(PICO_PIO_USB_DIR "${CMAKE_CURRENT_LIST_DIR}/pico_pio_usb")
add_subdirectory("${PICO_PIO_USB_DIR}" pico_pio_usb)

add_subdirectory(usb_device)
