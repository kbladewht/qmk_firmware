#include QMK_KEYBOARD_H
#include "hal_pal.h"
#include "actionuart.h"
#include "outputselect.h"
#include "uart.h"
#include "eeconfig.h"
#include "eeprom.h"

void uartSendByAction(uint8_t actionCode){

    xprintf("*****action code is %02X...\n"+actionCode);

    uart_write(0xFD);

    uart_write(actionCode); //0x02 is to wakeup

    for(int i=0;i<8;i++){
          uart_write(0x01);
    }

    uart_write(0xFF);
    xprintf("**** end ....=====*action code is %02X...\n"+actionCode);
}

void writeHighPinOut(pin_t pin){
    gpio_set_pin_output(pin);
    gpio_write_pin_high(pin);
}


void switch_cols_gpio_from_3V(pin_t pin){
    writeHighPinOut(pin);
}

void writeLowPinOut(pin_t pin){
    gpio_set_pin_output(pin);
    gpio_write_pin_low(pin);
}

void writeHighPinOutOD(pin_t pin){
    // gpio_set_pin_output_open_drain(pin);
    // gpio_write_pin_high(pin);
}

void writeLowPinOutOD(pin_t pin){
    // gpio_set_pin_output_open_drain(pin);
    // gpio_write_pin_low(pin);
}

void pair_blueMode(void){
    xprintf("pair_blueMode  ....");
    uartSendByAction(PAIRCODE);
}

void go_bl_dfu(void){
    xprintf("go_bl_dfu ....");
    uartSendByAction(KB_RADIO_DFU);
}

void channel_common(uint8_t channel_v) {
    xprintf("****channel to %02X ....", channel_v);
    uartSendByAction(channel_v);
}
void unpair_current_BLE(void){
    xprintf("unpair_blueMode to do ....");
    uartSendByAction(UNPAIRCODE);
}

void reset_current_BLE(void){
    xprintf("reset_current_BLE to do ....");
    uartSendByAction(RESET_CODE);
}

void show_adc_power(uint8_t f[]){
    xprintf("show_adc_power.");


    uart_write(0xFD);

    uart_write(ADC_DISPALY_CODE); //0x06 is to adc pass in

    for(int i=0;i<8;i++){
          uart_write(0x01);
    }

    uart_write(0xFF);
}

void bluetooth_switch_one(int swc){
    xprintf("bluetooth_switch_one to do %d....",swc);
    if(swc == 0){
        uartSendByAction(0x05);
         xprintf("Channel 1 %d....",swc);
    }
    if(swc == 1){
        uartSendByAction(0x06);
         xprintf("Channel 2 %d....",swc);
    } if(swc == 2){
        uartSendByAction(0x07);
         xprintf("Channel 3 %d....",swc);
    }

}

void turn_on_led(pin_t pin){
    if(pin == -1){
        return;
    }
    if(LED_ON_HIGH==1){
        gpio_write_pin_high(pin);
    }else{
        gpio_write_pin_low(pin);
    }
}



void turn_off_led(pin_t pin){
    // if(LED_ON_HIGH==1){
    //     gpio_write_pin_low(pin);
    // }else{
    //     gpio_write_pin_high(pin);
    // }
}


uint8_t showled=0;


void showPerChannel2(void) {

}

void showLEDInit(void) {

}


void flyInit(void){

    #if defined (POWER_LED)
        if(POWER_LED != -1){
            gpio_set_pin_output(POWER_LED);
            turn_on_led(POWER_LED);
        }
    #endif

    #if defined (USB_PIN_LED)
        turnON_usb_led();
    #endif
    // writeHighPinOut(WK_PIN);
    xprintf("This will only init once ....");

}

void go_bl_dfu_ble(void){
    xprintf("go blue tooth dfu ...%02x./n",KB_BLE_DFU);
    uartSendByAction(KB_BLE_DFU);
}
