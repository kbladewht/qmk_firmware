#include <stdbool.h>

#include "ch.h"
#include "hal.h"

static volatile bool c1_stop_flag;
static volatile bool c1_restart_flag;

static THD_WORKING_AREA(wa_c1_idle, 256);

void c1_before_flash_operation(void) {
    c1_stop_flag = true;
    while (c1_stop_flag) {
        continue;
    }
}

void c1_after_flash_operation(void) {
    c1_restart_flag = true;
    while (c1_restart_flag) {
        continue;
    }
}

static void c1_trap_for_flash_operation(void) {
    if (c1_stop_flag) {
        c1_stop_flag = false;
        while (!c1_restart_flag) {
            continue;
        }
        c1_restart_flag = false;
    }
}

static THD_FUNCTION(c1_idle, arg) {
    (void)arg;

    while (true) {
        c1_trap_for_flash_operation();
        chThdSleepMilliseconds(1);
    }
}

void c1_main(void) {
    chSysWaitSystemState(ch_sys_running);
    chInstanceObjectInit(&ch1, &ch_core1_cfg);
    chSysUnlock();

    chThdCreateStatic(wa_c1_idle, sizeof(wa_c1_idle), NORMALPRIO, c1_idle, NULL);
}
