#include QMK_KEYBOARD_H
#include "hal_pal.h"
#include "rp_qf.h"
#include "actionuart.h"
#define GPIO_PIN_INVALID -1 // 自定义无效引脚常量


bool power_pin_inited = false;
void power_pin_init(void) {
  if (power_pin_inited) return;
  power_pin_inited = true;
  #if defined POWER_PIN
  writeLowPinOutOD(POWER_PIN);
  #endif
}


uint8_t getDIODE_DIRECTION(void){
    return DIODE_DIRECTION;
}


void turnOFF_usb_led(void) {
    #if defined (USB_PIN_LED)
     turn_off_led(USB_PIN_LED);
    #endif
}

void turnoff_power_led(void) {
   #if defined (POWER_LED)
    if(POWER_LED != GPIO_PIN_INVALID){
        turn_off_led(POWER_LED);
    }
   #endif
}

void turnon_power_led(void) {
   #if defined (POWER_LED)
    if(POWER_LED != GPIO_PIN_INVALID){
            turn_on_led(POWER_LED);
    }
   #endif
}


void turnon_caps_led(void){
    #if defined(LED_CAPS_LOCK_PIN)
        turn_on_led(LED_CAPS_LOCK_PIN);
    #endif
}


void turnoff_caps_led(void){
    #if defined(LED_CAPS_LOCK_PIN)
        turn_off_led(LED_CAPS_LOCK_PIN);
    #endif
}


 #ifdef  HAND_WIRE_DETECT

void setWKPin_low(void) {
    gpio_write_pin_low(WK_PIN);
}


void setWKPin_high(void) {
      writeHighPinOut(WK_PIN);
}

uint8_t readWKPin(void) {
   return gpio_read_pin(WK_PIN);
}


pin_t get_handwire_detect_pin(void){
    return HAND_WIRE_DETECT;
}


uint8_t read_handwire_detect(void) {

     return gpio_read_pin(HAND_WIRE_DETECT);
}



void setHandWireLow(void) {
     #if defined (HAND_WIRE_DETECT)
     gpio_set_pin_input_low(HAND_WIRE_DETECT);
        #endif
}
#endif


uint32_t* get_row_pins(void) {
    static uint32_t row_pins[MATRIX_ROWS] = MATRIX_ROW_PINS;
    return row_pins;
}

uint32_t* get_col_pins(void) {
    static  uint32_t col_pins[MATRIX_COLS] = MATRIX_COL_PINS;
    return col_pins;
}

uint8_t get_row_length(void) {
   return MATRIX_ROWS;
}

uint8_t get_col_length(void) {
   return MATRIX_COLS;
}

// 定义自己的回调函数
void mr_callback(uint gpio, uint32_t events) {
    if (events & GPIO_IRQ_EDGE_FALL) {
        printf("Detected Falling Edge on GPIO %d\n", gpio);
    }
}

void board_init(void) {

#ifdef START_IO
    // enableLineEvent_FallingEdge(START_IO, mr_callback);
    //默认开启上拉模式, 一旦检测到下降沿, 就会触发测试,这个会检测button
    writeHighPinInOD(START_IO);
#endif

}

