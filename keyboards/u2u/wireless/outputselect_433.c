#include QMK_KEYBOARD_H
#include "outputselect.h"
#include "usb_util.h"
#include "eeconfig.h"
#include "report.h"
#include "hal_pal.h"
#include "actionuart.h"

// extern u16 MATRIX_ROWS_API;
// extern u16 MATRIX_COLS_API;
// extern u16 RADIO_LED_INDEX_API;

uint8_t desired_output = OUTPUT_DEFAULT;

static uint32_t kb_lock_status = 0;

void set_kb_lock_status(uint32_t kb_lock_statuss) {
    kb_lock_status = kb_lock_statuss;
}

uint32_t get_kb_lock_status(void) {
    return  kb_lock_status;
}


void set_output(uint8_t output) {

    set_output_user(output);
    //eeconfig_update_user((uint32_t)output);
}

void set_output_default(uint8_t output) {
    desired_output = output;
}

/** \brief Set Output User
 *
 * FIXME: Needs doc
 */
__attribute__((weak)) void set_output_user(uint8_t output) {
    desired_output = output;
}


/** \brief Auto Detect Output
 *
 * FIXME: Needs doc
 */
uint8_t auto_detect_output(void) {
   if (usb_connected_state()) {
        return OUTPUT_USB;
    }

    return OUTPUT_BLUETOOTH;  // should check if BT is connected here

}

uint8_t previousMode = OUTPUT_DEFAULT;

uint8_t get_mode_before_sleep(void){
    return previousMode;
}

// uint8_t where_to_send(void) {

//     #ifndef HAND_WIRE_DETECT // if not defined, assume it's always return usb
//         return OUTPUT_USB;
//     #endif

//     uint8_t currMode = desired_output;
//     if(previousMode == currMode){
//         return currMode;
//     }

//    // xprintf("currMode11  is %d!!\n",currMode);

//     if(currMode == OUTPUT_BLUETOOTH) {
//         if(keymap_config.nkro == 1){
//             keymap_config.nkro = 0;
//             eeconfig_update_keymap(&keymap_config);
//             xprintf("close nkro for ble mode !!!\n");
//         }
//         // turnOFF_usb_led();
//         // setWKPin_high();
//         xprintf("writeHighPinOut  WK_PIN to high !!!\n");
//     }else{
//         if(keymap_config.nkro == 0){
//             keymap_config.nkro = 1;
//             xprintf("open nkro for usb mode !!!\n");
//         }
//         // QF_RESET;
//     }
//     previousMode = currMode;
//     xprintf("currMode  is %d!!\n",currMode);

//     return currMode;
// }

uint8_t cap_qf_status = 0;
uint8_t cap_qf_ble_status = 0;

uint8_t num_qf_status = 0;
uint8_t num_qf_ble_status = 0;


void set_cap_qf_ble_status(uint8_t cstatus) {

    cap_qf_ble_status =cstatus;
}

uint8_t get_cap_qf_ble_status(void) {

    return  cap_qf_ble_status;
}


void set_cap_qf_status(uint8_t cstatus) {

    cap_qf_status =cstatus;
}

uint8_t get_cap_qf_status(void) {

    return  cap_qf_status;
}


void set_num_qf_status(uint8_t cstatus) {

    num_qf_status =cstatus;
}

uint8_t get_num_qf_status(void) {

    return  num_qf_status;
}
