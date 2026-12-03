
#pragma once

// override backing_store_lock/unlock to control core1
#pragma weak backing_store_lock
#pragma weak backing_store_unlock


#define PIO_USB_DP_PIN_DEFAULT 19
#define ENABLE_U2U
#define CONTROL_3157_IO 10
#define KB_TEST_LED 13
// #define KB_MATRIX_LED 14
#define KQ_PIN_LED 11
#define LED_ON_HIGH 1
// #define SKIP_QF
#define START_IO 9  //Start IO use to start Measure Latency testing
#define NO_USB_STARTUP_CHECK

#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 800U
#define DYNAMIC_KEYMAP_MACRO_COUNT 255

#undef VIAL_COMBO_ENTRIES
#define VIAL_COMBO_ENTRIES 128
#define DYNAMIC_KEYMAP_LAYER_COUNT 32
// #define virtser_DISABLE_VIRTSER
// #define virtser_VIRTSER_QF
#define HOT_PLUG_QF
