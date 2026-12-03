#include QMK_KEYBOARD_H
#include "hal_pal.h"
#include "actionuart.h"
#include "uart.h"
#include "eeconfig.h"
#include "eeprom.h"
#include <stdbool.h>
#include <stdint.h>
#include "hardware/gpio.h"


void writeHighPinOut(pin_t pin){
    gpio_set_pin_output(pin);
    gpio_write_pin_high(pin);
}


void writeLowPinOut(pin_t pin){
    gpio_set_pin_output(pin);
    gpio_write_pin_low(pin);
}

void writeHighPinInOD(pin_t pin){
     gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);    // 设置为输入模式
    gpio_pull_up(pin);             // 启用上拉电阻
}

void writeLowPinInOD(pin_t pin){
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);    // 设置为输入模式
    gpio_pull_down(pin);   // 启用下拉电阻
}

// 模拟开漏输出的低电平：主动拉低引脚
void setPinOpenDrainLow(pin_t pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);   // 输出模式
    gpio_put(pin, 0);              // 拉低引脚电平
}

void turn_on_led(pin_t pin){
    if(LED_ON_HIGH==1){
        gpio_write_pin_high(pin);
    }else{
        gpio_write_pin_low(pin);
    }
}
// #include "hardware/irq.h"
// void enableLineEvent_FallingEdge(pin_t pin, gpio_irq_callback_t callback){
// irq_set_enabled(DMA_IRQ_0, true);

//     // 初始化引脚为输入模式，并启用内部上拉
//     gpio_init(pin);
//     gpio_set_dir(pin, GPIO_IN);       // 设置为输入
//     gpio_pull_up(pin);                // 启用内部上拉电阻

//     // 启用下降沿中断并设置回调函数
//     gpio_set_irq_enabled_with_callback(pin, GPIO_IRQ_EDGE_FALL, true, callback);
// }
