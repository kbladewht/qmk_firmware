// Copyright 2023 sekigon-gonnoc (@sekigon-gonnoc)
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// override backing_store_lock/unlock to control core1
#pragma weak backing_store_lock
#pragma weak backing_store_unlock


// this is mini V5
#define PIO_USB_DP_PIN_DEFAULT 19
#define PIO_USB_PINOUT_QF PIO_USB_PINOUT_DMDP
#define ENABLE_U2U
#define CONTROL_3157_IO 11
#define KB_TEST_LED 14
#define LED_ON_HIGH 1
#define SKIP_QF
#define START_IO 9

#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 800U
