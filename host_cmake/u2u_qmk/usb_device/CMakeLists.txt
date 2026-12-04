set(target_name usb_device)
add_executable(${target_name})

set(host_source_dir "${CMAKE_CURRENT_LIST_DIR}/../host_hid_to_device_cdc")
set(repo_root "${CMAKE_CURRENT_LIST_DIR}/../../..")
set(qmk_object_dir "${repo_root}/build_out/qmk_core0/obj_u2u_ull_v17_core0test")
set(pio_usb_dcd "${PICO_TINYUSB_PATH}/src/portable/raspberrypi/pio_usb/dcd_pio_usb.c")
set(pio_usb_hcd "${PICO_TINYUSB_PATH}/src/portable/raspberrypi/pio_usb/hcd_pio_usb.c")
set(ws2812_pio "${CMAKE_CURRENT_LIST_DIR}/../ws2812.pio")

set(qmk_core_objects
  "${qmk_object_dir}/build_out/qmk_core0/obj_u2u_ull_v17_core0test/src/default_keyboard.o"
  "${qmk_object_dir}/eeprom_driver.o"
  "${qmk_object_dir}/nvm_eeconfig.o"
  "${qmk_object_dir}/platforms/suspend.o"
  "${qmk_object_dir}/protocol/host.o"
  "${qmk_object_dir}/protocol/report.o"
  "${qmk_object_dir}/protocol/usb_device_state.o"
  "${qmk_object_dir}/protocol/usb_util.o"
  "${qmk_object_dir}/quantum/action.o"
  "${qmk_object_dir}/quantum/action_layer.o"
  "${qmk_object_dir}/quantum/action_tapping.o"
  "${qmk_object_dir}/quantum/action_util.o"
  "${qmk_object_dir}/quantum/bitwise.o"
  "${qmk_object_dir}/quantum/debounce/sym_defer_g.o"
  "${qmk_object_dir}/quantum/dynamic_keymap.o"
  "${qmk_object_dir}/quantum/eeconfig.o"
  "${qmk_object_dir}/quantum/keyboard.o"
  "${qmk_object_dir}/quantum/keycode_config.o"
  "${qmk_object_dir}/quantum/keymap_common.o"
  "${qmk_object_dir}/quantum/keymap_introspection.o"
  "${qmk_object_dir}/quantum/led.o"
  "${qmk_object_dir}/quantum/logging/debug.o"
  "${qmk_object_dir}/quantum/logging/print.o"
  "${qmk_object_dir}/quantum/logging/sendchar.o"
  "${qmk_object_dir}/quantum/matrix_common.o"
  "${qmk_object_dir}/quantum/mousekey.o"
  "${qmk_object_dir}/quantum/pointing_device/pointing_device.o"
  "${qmk_object_dir}/quantum/pointing_device/pointing_device_auto_mouse.o"
  "${qmk_object_dir}/quantum/bootmagic/bootmagic.o"
  "${qmk_object_dir}/quantum/process_keycode/process_default_layer.o"
  "${qmk_object_dir}/quantum/process_keycode/process_grave_esc.o"
  "${qmk_object_dir}/quantum/process_keycode/process_magic.o"
  "${qmk_object_dir}/quantum/process_keycode/process_oneshot.o"
  "${qmk_object_dir}/quantum/process_keycode/process_quantum.o"
  "${qmk_object_dir}/quantum/process_keycode/process_space_cadet.o"
  "${qmk_object_dir}/quantum/process_keycode/process_tri_layer.o"
  "${qmk_object_dir}/quantum/quantum.o"
  "${qmk_object_dir}/quantum/send_string/send_string.o"
  "${qmk_object_dir}/quantum/sync_timer.o"
  "${qmk_object_dir}/quantum/tri_layer.o"
  "${qmk_object_dir}/quantum/via.o"
  "${qmk_object_dir}/quantum/nvm/eeprom/nvm_dynamic_keymap.o"
  "${qmk_object_dir}/quantum/nvm/eeprom/nvm_via.o"
  "${qmk_object_dir}/raw_hid.o"
)

foreach(qmk_object IN LISTS qmk_core_objects)
  if(NOT EXISTS "${qmk_object}")
    message(FATAL_ERROR "QMK core object missing: ${qmk_object}. Run host_cmake/u2u_qmk/build.sh.")
  endif()
endforeach()

# Native USB is the CDC device for logs; PIO-USB is the HID host.
target_sources(${target_name} PRIVATE
  "${host_source_dir}/host_hid_to_device_cdc.c"
  "${host_source_dir}/qmk_pico_core.c"
  "${host_source_dir}/qmk_pico_console.c"
  "${host_source_dir}/qmk_pico_raw_hid.c"
  "${host_source_dir}/qmk_pico_flash_eeprom.c"
  "${host_source_dir}/qmk_pico_platform.c"
  "${host_source_dir}/joystick_hid.c"
  "${host_source_dir}/rgb_led.c"
  "${host_source_dir}/usb_descriptors.c"
  "${host_source_dir}/pio_usb_host_compat.c"
  "${pio_usb_dcd}"
  "${pio_usb_hcd}"
  ${qmk_core_objects}
)

pico_generate_pio_header(${target_name} "${ws2812_pio}")

set_source_files_properties("${pio_usb_hcd}" PROPERTIES
  COMPILE_OPTIONS "-include;${host_source_dir}/pio_usb_host_compat.h"
)
set_source_files_properties("${host_source_dir}/qmk_pico_raw_hid.c" PROPERTIES
  COMPILE_DEFINITIONS RAW_ENABLE
)

target_compile_definitions(${target_name} PRIVATE
  PIO_USB_USE_TINYUSB
  CONSOLE_ENABLE
  PICO_FLASH_APP_SIZE_BYTES=${PICO_FLASH_APP_SIZE_BYTES}
)
target_include_directories(${target_name} PRIVATE
  "${host_source_dir}"
  "${repo_root}"
  "${repo_root}/tmk_core/protocol"
  "${repo_root}/tmk_core/common"
  "${repo_root}/quantum"
  "${repo_root}/keyboards/u2u/ull/v17"
  "${repo_root}/keyboards/u2u/ull/v17/keymaps/core0test"
)
target_link_libraries(${target_name} PRIVATE pico_stdlib pico_flash hardware_flash pico_pio_usb hardware_pio tinyusb_device tinyusb_host)

# QMK's objects use short wchar_t; that type does not cross the Pico/QMK API boundary.
target_link_options(${target_name} PRIVATE -Wl,--no-wchar-size-warning -Xlinker --print-memory-usage)
target_compile_options(${target_name} PRIVATE -Wall -Wextra)
pico_add_extra_outputs(${target_name})

