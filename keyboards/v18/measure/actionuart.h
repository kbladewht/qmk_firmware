#include QMK_KEYBOARD_H
#include "hal_pal.h"
#include "uart.h"
#include "hardware/gpio.h"

#define GPIO_PIN_INVALID -1 // 自定义无效引脚常量
#define SLEEPCODE 0x02
#define PAIRCODE 0x03

#define UNPAIRCODE 0x04
#define RESET_CODE 0x05
#define ADC_DISPALY_CODE 0x06


void flyInit(void);
void writeHighPinOut(pin_t pin);

void writeLowPinOut(pin_t pin);


void turn_on_led(pin_t pin);
void turn_off_led(pin_t pin);

void writeHighPinInOD(pin_t pin);

void writeLowPinInOD(pin_t pin);

void mr_callback(uint gpio, uint32_t events);

void enableLineEvent_FallingEdge(pin_t pin, gpio_irq_callback_t callback);
