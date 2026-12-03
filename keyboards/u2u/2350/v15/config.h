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


#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 800U
#    define DYNAMIC_MACRO_SIZE 1024
#define PICO_RP2350

// #ifndef __force_inline
// #define __force_inline inline __attribute__((always_inline))
// #endif
#ifndef __unused
#define __unused __attribute__((unused))
#endif
#ifndef __CONCAT
#define __CONCAT(a,b) a##b
#endif
#define _PICO_VERSION_H
#define PICO_SDK_VERSION_MAJOR 2
#define PICO_SDK_VERSION_MINOR 0
#define PICO_SDK_VERSION_REVISION 0
#define PICO_SDK_VERSION_STRING   "2.0.0"

#define PICO_USE_SW_SPIN_LOCKS 0
#undef PICO_RP2040
#define CORTEX_FAST_PRIORITIES 1
#undef CORTEX_MODEL
// #define CORTEX_MODEL 33    /* Cortex-M33 */
#define RP2350
#define CH_CFG_USE_SMP 0
