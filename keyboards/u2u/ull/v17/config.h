#pragma once

// override backing_store_lock/unlock to control core1
#pragma weak backing_store_lock
#pragma weak backing_store_unlock


#define PIO_USB_DP_PIN_DEFAULT 11
#define ENABLE_U2U
#define CONTROL_3157_IO 8
#define KB_TEST_LED 13
#define KQ_PIN_LED 9
#define LED_ON_HIGH 1
#define SKIP_QF
#define START_IO 10  //Start IO use to start Measure Latency testing


#define RP2350_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2350_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 800U

#define DYNAMIC_KEYMAP_MACRO_COUNT 32
#define DYNAMIC_KEYMAP_LAYER_COUNT 32
#define HOT_PLUG_QF

/* RP2350 / pico-sdk compatibility for the copied PIO-USB host stack */
#define PICO_RP2350
#define RP2350
#define _PICO_VERSION_H
#define PICO_SDK_VERSION_MAJOR 2
#define PICO_SDK_VERSION_MINOR 0
#define PICO_SDK_VERSION_REVISION 0
#define PICO_SDK_VERSION_STRING "2.0.0"
#define PICO_USE_SW_SPIN_LOCKS 0
#undef PICO_RP2040
#define CORTEX_FAST_PRIORITIES 1
#undef CORTEX_MODEL
#define CH_CFG_USE_SMP 0

#define TUP_DCD_ENDPOINT_MAX 16

#ifndef __unused
#define __unused __attribute__((unused))
#endif
#ifndef __CONCAT
#define __CONCAT(a,b) a##b
#endif
