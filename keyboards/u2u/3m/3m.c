
#include "3m.h"
#include <stdint.h>
#include "quantum.h"
#include "keyboard.h"
#include "bootloader.h"
#include "c1.h"

static uint8_t currChannel = 0;
static bool    initChannel = false;

uint8_t get_curr_ram_channel(void) {
    if (initChannel == false) {
        currChannel = eeconfig_read_EECONFIG_SEND_MODE();
        initChannel = true;
    }
    //xprintf("***get_curr_ram_channel is %d\n", currChannel);
    return currChannel;
}

#define USB_MODE 0

void update_curr_ram_BLE_by52810(uint8_t val) {
    if (initChannel == false) {
        currChannel = eeconfig_read_EECONFIG_SEND_MODE();
        initChannel = true;
    }

    // 如果当前是USB 模式,那么跳过
    if (currChannel == USB_MODE) {
        xprintf("EECONFIG_SEND_MODE is USB, skipped\n");
        return;
    }

    // 如果当前ram 不一致,更新
    if (currChannel != val && val <= 3 && val >= 1) {
        eeconfig_write_EECONFIG_SEND_MODE(val);
        xprintf("EECONFIG_SEND_MODE was updated from %d to %d\n", currChannel, val);
    }
}

void set_curr_ram_channel(uint8_t val) {
    currChannel = val;
}

uint8_t eeconfig_read_EECONFIG_SEND_MODE(void) {
    return eeprom_read_byte(EECONFIG_SEND_MODE);
}
#include "eeconfig.h"
void eeconfig_write_EECONFIG_SEND_MODE(uint8_t val) {

    // set_stop_qf_true();
    initChannel = false;
    eeprom_write_byte(EECONFIG_SEND_MODE, val);

    xprintf("eeconfig_write_EECONFIG_SEND_MODE -->%d\n", val);

    // get_curr_ram_channel();
}

#include "hardware/watchdog.h"
void mcu_reset(void) {
    watchdog_reboot(0, 0, 0);
}

void board_init_3m(void) {}
#include "raw_hid.h"
// Keyboard level code can override this to handle custom messages from VIA.
// See raw_hid_receive() implementation.
// DO NOT call raw_hid_send() in the override function.
void raw_hid_receive_kb(uint8_t *data, uint8_t length) {
    uint8_t *command_id = &(data[0]);
    //*command_id         = id_unhandled;

    // NRF_LOG_INFO("data[0] is 3 *************** %d",data[0]);
    switch (*command_id) {
        case 0x0B:
            raw_hid_send(data, length);
            bootloader_jump();
            break;

        default:
            break;
    }
}
