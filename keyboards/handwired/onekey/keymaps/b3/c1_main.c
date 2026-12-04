#include "ch.h"
#include "hal.h"

static THD_WORKING_AREA(wa_c1_idle, 256);

static THD_FUNCTION(c1_idle, arg) {
    (void)arg;

    while (true) {
        chThdSleepMilliseconds(1000);
    }
}

void c1_main(void) {
    chSysWaitSystemState(ch_sys_running);
    chInstanceObjectInit(&ch1, &ch_core1_cfg);
    chSysUnlock();

    chThdCreateStatic(wa_c1_idle, sizeof(wa_c1_idle), NORMALPRIO, c1_idle, NULL);
}
