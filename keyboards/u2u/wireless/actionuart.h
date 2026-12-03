#pragma once
#include QMK_KEYBOARD_H
#include "hal_pal.h"
// #include "powermstop.h"
#include "outputselect.h"
// #include "stm32_qf.h"

#include "rp_qf.h"
#include "uart.h"


#define KB_REDOX 0x11


// #define RADIO_CHANNAL_10 0x0D

void show_adc_power(uint8_t f[]);
void uartSendByAction(uint8_t actionCode);

void go_bl_dfu(void);
void pair_blueMode(void);
void unpair_current_BLE(void);
void reset_current_BLE(void);
void flyInit(void);
void writeHighPinOut(pin_t pin);
void switch_cols_gpio_from_3V(pin_t pin);

void writeLowPinOut(pin_t pin);
void showPerChannel2(void);
void bluetooth_switch_one(int swc);

void channel_common(uint8_t ee);

void turn_on_led(pin_t pin);
void turn_off_led(pin_t pin);
void flyInit(void);

void writeHighPinOutOD(pin_t pin);

void writeLowPinOutOD(pin_t pin);

