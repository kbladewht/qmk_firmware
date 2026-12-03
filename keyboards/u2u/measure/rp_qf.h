
#pragma once

#include <stdint.h>

#define QF_LED_EMPTY -1

bool ENCODERS_PAD_A_enable(void);
pin_t* getEncodersPadA(void);
pin_t* getEncodersPadB(void);
uint8_t getDIODE_DIRECTION(void);

bool power_pin_enable(void);
void turnOFF_usb_led(void);

void turnoff_power_led(void);
void turnon_power_led(void);

void turnon_caps_led(void);
void turnoff_caps_led(void);
bool caps_pin_enable(void);

void setWKPin_high(void);
void setWKPin_low(void);
uint8_t readWKPin(void);
uint8_t read_POWER_LED(void);

uint16_t getSLEEP_SEC_RGB(void);

void process_LED_status(void);

uint8_t read_handwire_detect(void);
pin_t get_handwire_detect_pin(void);
void setHandWireLow(void);
void process_handle_wk_event(void);

uint32_t* get_row_pins(void);
uint32_t* get_col_pins(void);

uint8_t get_row_length(void);

uint8_t get_col_length(void);
