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

pin_t get_CHANNEL0_LED_PIN_pin(void){
    #ifdef CHANNEL0_LED_PIN
        return CHANNEL0_LED_PIN;
    #else
        return GPIO_PIN_INVALID;
    #endif
}

pin_t get_CHANNEL1_LED_PIN_pin(void){
    #ifdef CHANNEL1_LED_PIN
        return CHANNEL1_LED_PIN;
    #else
        return GPIO_PIN_INVALID;
    #endif
}

pin_t get_CHANNEL2_LED_PIN_pin(void){
    #ifdef CHANNEL2_LED_PIN
        return CHANNEL2_LED_PIN;
    #else
        return GPIO_PIN_INVALID;
    #endif
}

pin_t get_CHANNEL4_LED_PIN_pin(void){
    #ifdef CHANNEL4_LED_PIN
        return CHANNEL4_LED_PIN;
    #else
        return GPIO_PIN_INVALID;
    #endif
}



uint8_t getDIODE_DIRECTION(void){
    return DIODE_DIRECTION;
}

bool BLINK_BLE_LED_enable(void){
    #if defined(BLINK_BLE_LED)
        return true;
    #else
        return false;
    #endif
}

bool FN_BLE__RGB_LED_enable(void){
    #if defined(FN_BLE__RGB_LED)
        return true;
    #else
        return false;
    #endif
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



// Force Override API

extern void board_init_qf(void);
void board_init(void) {
    board_init_qf();
}


extern bool process_record_user_qf(uint16_t keycode, keyrecord_t *record);


#define GPIO_PIN_INVALID -1 // 自定义无效引脚常量

extern void matrix_scan_user_qf(void);

 static uint32_t reset_timer = 0;
 static uint32_t count_qf = 0;
void matrix_scan_user_self(void) {

    if(count_qf == 0) {
        reset_timer = timer_read32();
    }
    count_qf++;
    if(timer_elapsed32(reset_timer) > 1000) {
        // xprintf("Scan times -->  %ld Per second \n", count_qf);
        count_qf=0;
    }
 /**
        Run any customized code here
     */

}

void matrix_scan_user(void) {
    matrix_scan_user_qf();
    // process_record_user_qf();
    matrix_scan_user_self();
}


