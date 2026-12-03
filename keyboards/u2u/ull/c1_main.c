
#include QMK_KEYBOARD_H
#include "c1.h"
#include "ch.h"
#include "hal.h"
#include "uart.h"
#include "pico/platform.h"

// 1ms repeat timer for USB frame
extern void pio_usb_host_frame(void);

static virtual_timer_t vt;
static volatile bool   c1_stop_flag;
static volatile bool   c1_restart_flag;

static uint32_t next_sof;

static void __no_inline_not_in_flash_func(timer_cb)(virtual_timer_t *_vt, void *_) {
    static bool sync;

    // Adjust frame interval to 1ms
    uint32_t enter_time = st_lld_get_counter();
    if (enter_time >= next_sof) {
        sync = false;
    } else {
        while (st_lld_get_counter() <= next_sof) {
            continue;
        }
    }

    // Start USB frame
    pio_usb_host_frame();

    // Schedule next frame
    if (!sync) {
        sync     = true;
        next_sof = enter_time + 1010;
    } else {
        next_sof += 1000;
    }
}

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

static void __no_inline_not_in_flash_func(c1_trap_for_flash_operation)(void) {
    if (c1_stop_flag) {
        chVTReset(&vt);
        c1_stop_flag = false;
        while (!c1_restart_flag) {
            continue;
        }
        c1_restart_flag = false;
        chVTSetContinuous(&vt, TIME_MS2I(1), timer_cb, NULL);
    }
}
static uint32_t count22 = 0;

// Main process for core1
#include "rasi_cb.h"
#define TIMEOUT 5000 // 5秒 = 5000毫秒

uint32_t    last_trigger_time = 0; // 上次触发的时间
extern void startKeyTest(void);
#ifdef START_IO
void        check_and_trigger_event(void) {
    uint32_t current_time = timer_read(); // 获取当前时间

    bool btn_status = gpio_read_pin(START_IO);
    if (btn_status == false) { // false 是探测是否这个开关接地 了
        // 如果当前时间与上次触发时间差超过5秒，则触发
        if ((current_time - last_trigger_time) > TIMEOUT) {
            startKeyTest();
            last_trigger_time = current_time; // 更新上次触发时间

            xprintf("Manual Trigger Started effect.... \n");
        }
    }
}
#endif
extern void     writeHighPinInOD(pin_t pin);
extern uint32_t testCount;
extern void     start_trigger(bool pressDown);
extern uint32_t live_count_qf;
uint32_t        live_count_qf_last = 0;
static THD_WORKING_AREA(wa_c1_main_task_wrapper, 2048);
uint32_t preTestCnt = 0;
static THD_FUNCTION(c1_main_task_wrapper, arg) {
    while (1) {
        count22++;
#ifdef QF_DELAY_TEST
        check_and_trigger_event();

        if (count22 % 10000 == 0) {
            writeHighPinInOD(START_IO);
            // uint8_t manual_trigger_btn = gpio_read_pin(START_IO);
            uint8_t status3157 = gpio_read_pin(CONTROL_3157_IO);

            // xprintf("core1 seq/start 3157 status is  %ld/%d \n",count22/10000,status3157);
            extern volatile uint8_t startFlag;
            if (testCount < 204 && testCount > 0 && startFlag) {
                if (preTestCnt == 0) {
                    preTestCnt = testCount;
                } else {
                    if (preTestCnt == testCount) {
                        if (status3157 == 0) {
                            testCount--;
                            start_trigger(true);
                            xprintf("Need retrigger press down");
                        } else {
                            testCount--;
                            start_trigger(false);
                            xprintf("Need retrigger press up");
                        }
                    } else {
                        preTestCnt = testCount;
                    }
                }
                // if(status3157 == 0){
                //   //  testCount--;
                //    // start_trigger(true);
                // }
            }
        }
#endif


 if(count22 % 50000==0 || count22<10){
            xprintf("core1 seq is  %ld\n",count22/10000);

            if (live_count_qf != live_count_qf_last) {
                xprintf("Normal Heart Beat %ld,%ld\n", live_count_qf,live_count_qf_last);
                live_count_qf_last = live_count_qf;

            }else{
                if(count22 > 80000){
                    xprintf("Live Counter same %ld,%ld no device detected,reset MCU \n", live_count_qf,live_count_qf_last);
                    #ifdef HOT_PLUG_QF
                    mcu_reset();
                    count22=0;
                    #endif
                }else{
                    xprintf("Init for first time %ld,%ld\n", live_count_qf,live_count_qf_last);
                }
            }

        }

        c1_main_task();
        c1_trap_for_flash_operation();
        chThdSleepMicroseconds(125);
    }
}
#include "print.h"
// Entry point of core1
void c1_main(void) {
    uprintf("Keyboard report\n");
    chSysWaitSystemState(ch_sys_running);
    chInstanceObjectInit(&ch1, &ch_core1_cfg);
    chSysUnlock();

    // USB host stack uses PIO and DMA
    rp_peripheral_unreset(RESETS_ALLREG_PIO0);
    rp_peripheral_unreset(RESETS_ALLREG_PIO1);
    rp_peripheral_unreset(RESETS_ALLREG_DMA);

    // Initialize USB host stack
    uprintf("c1_usbh start\n");
    c1_usbh();
    uprintf("c1_usbh end\n");
    //   uart_init(115200);

    // Start main task
    chThdCreateStatic(wa_c1_main_task_wrapper, sizeof(wa_c1_main_task_wrapper), NORMALPRIO + 1, c1_main_task_wrapper, NULL);
}

// Start 1ms timer
void c1_start_timer(void) {
    uprintf("c1_start_timer start\n");
    chVTObjectInit(&vt);
    chVTSetContinuous(&vt, TIME_MS2I(1), timer_cb, NULL);
    next_sof = st_lld_get_counter() + 1010;
    uprintf("c1_start_timer end\n");
}
