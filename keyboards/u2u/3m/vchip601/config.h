
#pragma once

// override backing_store_lock/unlock to control core1
#pragma weak backing_store_lock
#pragma weak backing_store_unlock

/**
  PIO_USB_PINOUT_DPDM = 0,  // DM = DP+1
  PIO_USB_PINOUT_DMDP,      // DM = DP-1
 */
 //重要参数,决定方向的D+ D-引脚,他们谁在前面有用
// #define PIO_USB_PINOUT_QF PIO_USB_PINOUT_DMDP  //D+ will be 13 -1
#define PIO_USB_DP_PIN_DEFAULT 12   //D-
#define ENABLE_U2U
#define CONTROL_3157_IO 10
#define KB_TEST_LED 18
#define KQ_PIN_LED 7

#define LED_ON_HIGH 1
#define HAND_WIRE_DETECT 19
#define WK_PIN 11


#define UART_DRIVER SIOD1
#define UART_RX_PIN GP9 //GP9 must be rx
#define UART_TX_PIN GP8 //GP8 must be tx

#undef I2C_DRIVER                // 取消定义 I2C_DRIVER
#define I2C_DRIVER I2CD0        // 定义 I2C_DRIVER 为 I2CD0，使用 I2C0 接口

#define OLED_I2C_TIMEOUT 1000    // 设置 OLED I2C 超时为 1000ms

// 定义 I2C1 的 SDA 和 SCL 引脚
#define I2C1_SDA_PIN GP0         // 将 GP0 配置为 I2C1 的数据引脚
#define I2C1_SCL_PIN GP1         // 将 GP1 配置为 I2C1 的时钟引脚

#define OLED_TIMEOUT 60000       // 设置 OLED 超时为 60000ms

#define OLED_DISPLAY_128X32      // 定义 OLED 显示分辨率为 128x64
#define OLED_DISPLAY_HEIGHT 32
#define OLED_DISPLAY_WIDTH 128
#define OLED_FONT_HEIGHT 8
#define OLED_FONT_WIDTH 6
// #define OLED_BRIGHTNESS 128     // 可选：设置 OLED 亮度为 128
// #define OLED_FONT_H "keyboards/u2u/mini/lib/glcdfont.c" // 可选：设置 OLED 字体文件
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 500U

#define DYNAMIC_KEYMAP_MACRO_DELAY 20
#define NO_USB_STARTUP_CHECK


#define EECONFIG_KB_DATA_SIZE 10
#define EECONFIG_DFU_FLAG  (uint8_t *)37
#define EECONFIG_SEND_MODE  (uint8_t *)38
#define KB_TICKER_LIMIT  (uint32_t *)39
#define RP2040_MCUCONF


#define DYNAMIC_KEYMAP_MACRO_COUNT 255

#undef VIAL_COMBO_ENTRIES
#define VIAL_COMBO_ENTRIES 128
#define DYNAMIC_KEYMAP_LAYER_COUNT 32
// #define VIRTSER_ENABLE
