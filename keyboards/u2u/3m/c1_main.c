
#include QMK_KEYBOARD_H
#include "c1.h"
#include "ch.h"
#include "hal.h"
#include "pio_usb.h"
// #include "uart.h"
#include "pio_usb_ll.h"

// 1ms repeat timer for USB frame
extern void pio_usb_host_frame(void);

static virtual_timer_t vt;
static volatile bool   c1_stop_flag;
static volatile bool   c1_restart_flag;

static uint32_t next_sof;

static volatile bool   stop_qf=false;
void set_stop_qf_true(void) {
    stop_qf = true;
}

void set_stop_qf_false(void) {
    stop_qf = false;
}

extern  bool __no_inline_not_in_flash_func(connection_check_qf)(root_port_t *port);

static void __no_inline_not_in_flash_func(timer_cb)(virtual_timer_t *_vt, void *_) {

    if(stop_qf){
        return;
    }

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

    pio_usb_host_frame();

    // Schedule next frame
    if (!sync) {
        sync = true;
        next_sof = enter_time + 1010;
    }
    else {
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
    static uint32_t count22=0;


static uint32_t dog_feed_time = 0; // 自定义看门狗计数器

void init_watchdog(void) {
    dog_feed_time=0;
}

uint32_t get_dog_feed_time(void){
    if(dog_feed_time==0){
        return timer_read();
    }
    return dog_feed_time;
}
extern uint32_t live_count_qf;
uint32_t live_count_qf_last = 0;

static THD_WORKING_AREA(wa_c1_main_task_wrapper, 2048);
static THD_FUNCTION(c1_main_task_wrapper, arg) {
    init_watchdog(); // 初始化 Watchdog
    while (1) {
        count22++;
         // 喂狗
        // watchdog_update(); // 重置 Watchdog
        dog_feed_time = timer_read(); //Feed Dog
        if(count22 % 50000==0 || count22<10){
            xprintf("core1 seq is  %ld\n",count22/10000);
                        // 读取引脚13的状态
            // bool pin_state = readPin(11);

            // if (pin_state) {
            //     // 引脚13为高电平
            //     printf("Pin 11 is HIGH\n");
            // } else {
            //     // 引脚13为低电平
            //     printf("Pin 11 is LOW\n");
            // }

            if (live_count_qf != live_count_qf_last) {
                xprintf("Normal Heart  Beat %ld,%ld\n", live_count_qf,live_count_qf_last);

                live_count_qf_last = live_count_qf;

            }else{
                if(count22 > 10000){
                    xprintf("Live Counter same %ld,%ld no device detected,reset MCU \n", live_count_qf,live_count_qf_last);
                    mcu_reset();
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
    hal_lld_peripheral_unreset(RESETS_ALLREG_PIO0);
    hal_lld_peripheral_unreset(RESETS_ALLREG_PIO1);
    hal_lld_peripheral_unreset(RESETS_ALLREG_DMA);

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


// 禁止进入休眠
void tud_suspend_cb(bool remote_wakeup_en) {
    (void)remote_wakeup_en;
    // 不做任何事，不让 RP2040 睡眠
    // 你甚至可以在这里打印：
     printf("Host suspended, ignoring sleep\n");
}
