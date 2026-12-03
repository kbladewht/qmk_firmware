
#include "uart.h"
#include "quantum.h"
#include "outputselect.h"
#include "actionuart.h"
#include "3m.h"


static uint8_t QMK_LOCK[3];

static uint8_t memoryMode=0;

void process_LED_status_rp(void) {
    uint8_t checkByte = uart_read();
    //    printf("uart received header : %x\n",checkByte);

    if (checkByte == 0xFD) {
        uart_receive(QMK_LOCK, 3);
    }

    uint8_t endByte = QMK_LOCK[2]; //
    if (endByte != 0XFF) {
        return;
    }

    uint8_t ledFlag  = QMK_LOCK[0]; // LED
    uint8_t ledState = QMK_LOCK[1]; // LED state
   // xprintf("uart received ledFlag/ledState : %d ,%d\n", ledFlag, ledState);

    switch (ledFlag) {
        case 0x01: // caps led
            break;
        case 0x02: // Number Lock led
            break;
        case 0x03://03 mean channel led returned

            uint8_t targetMmode = ledState+1;
            if(targetMmode < 4){
               //
               if(memoryMode != targetMmode){
                 xprintf("Currnet wireless mode is BLE_%d\n", targetMmode);
                 xprintf("get_curr_ram_channel --> %d\n", get_curr_ram_channel());
                 memoryMode = targetMmode;
               }

            }
            if(targetMmode == 4){
                xprintf("Currnet wireless mode is RADIO");
            }

            //update_curr_ram_BLE_by52810(targetMmode);
            // xprintf("task test : %d\n", targetMmode);
            break;
    }

    for (uint8_t i = 0; i < 3; i++) {
        QMK_LOCK[i] = 0x00;
    }

}


