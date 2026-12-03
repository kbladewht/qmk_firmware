// Copyright 2023 sekigon-gonnoc (@sekigon-gonnoc)
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// override backing_store_lock/unlock to control core1
#pragma weak backing_store_lock
#pragma weak backing_store_unlock


#define PIO_USB_DP_PIN_DEFAULT 26
#define ENABLE_U2U
#define CONTROL_3157_IO 10
#define KB_TEST_LED 13
// #define KB_MATRIX_LED 14
#define KQ_PIN_LED 4
#define LED_ON_HIGH 1
#define SKIP_QF
#define START_IO 9  //Start IO use to start Measure Latency testing


#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 800U
// #    define DYNAMIC_MACRO_SIZE 1024
// #define DYNAMIC_MACRO_COUNT 100
#define DYNAMIC_KEYMAP_MACRO_COUNT 128
// // #undef COMBO_COUNT
// // #define COMBO_COUNT 200
#define VIAL_COMBO_ENTRIES 128
#define DYNAMIC_KEYMAP_LAYER_COUNT 16
// #define virtser_DISABLE_VIRTSER
