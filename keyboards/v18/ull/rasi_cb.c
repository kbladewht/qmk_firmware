// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

#include "print.h"

#include <stdbool.h>
#include "tusb.h"
#include "report_descriptor_parser.h"
#include "report_parser.h"
#include <stdint.h>
#include "rasi_cb.h"

#define MAX_SIZE 100

void keyboard_report_hook_cb(keyboard_parse_result_t const* report) {
   if (debug_enable) {
        uprintf("Keyboard report\n");
        for (int idx = 0; idx < sizeof(report->bits); idx++) {
            uprintf("%02X ", report->bits[idx]);
        }
        uprintf("\n");
        // uprintf("print original  report\n");
        // print_bit_indices(report);
   }
}

uint32_t start_time;
uint32_t end_time;


void start_trigger(bool pressDown) {
    // 记录开始时间
    start_time = timer_read();
    end_time = timer_read();

#ifdef CONTROL_3157_IO
    gpio_set_pin_output_push_pull(CONTROL_3157_IO);
#endif
    gpio_set_pin_output_push_pull(KB_TEST_LED);
    if(pressDown){
#ifdef CONTROL_3157_IO
        gpio_write_pin_high(CONTROL_3157_IO);
#endif
        gpio_write_pin_high(KB_TEST_LED);
        printf("Simulate Key down ,gpio is high \n");
    }else{
#ifdef CONTROL_3157_IO
        gpio_write_pin_low(CONTROL_3157_IO);
#endif
        gpio_write_pin_low(KB_TEST_LED);
        printf("Simulate Key up ,gpio is low.... \n");
    }

}


// 定义按键状态
typedef enum {
    KEY_UP,   // 弹起
    KEY_DOWN  // 按下
} Key_type;

// 定义结构体，包含时间差数组和按键状态
typedef struct {
    uint32_t time_diff_array[MAX_SIZE];  // 时间差数组
    Key_type type;               // 按键状态
} key_event;

key_event eventUpTrack;
key_event eventDownTrack;

// 定义一个数组用于存储 time_difference 的值
#define MAX_SIZE 100  // 定义数组的最大长度
uint32_t time_diff_array[MAX_SIZE];
uint32_t testCount=0;
uint32_t current_index=0;

void print_array(void) {
    uint32_t sumDown =0;
    uint32_t sumUp =0;
    for (uint32_t i = 0; i < MAX_SIZE; i++) {
        printf("Current press down %ld is %ld ms \n",i+1,eventDownTrack.time_diff_array[i]);
         wait_ms(10);
        sumDown += eventDownTrack.time_diff_array[i];
    }


    for (uint32_t i = 0; i < MAX_SIZE; i++) {
        printf("Current press up %ld is %ld ms \n",i+1,eventUpTrack.time_diff_array[i]);
         wait_ms(10);
        sumUp += eventUpTrack.time_diff_array[i];
    }


    printf("Average press Down is %ld.%ld ms\n",  sumDown / 100,sumDown%100);
     wait_ms(10);
    printf("Average press Up is %ld.%ld ms\n",  sumUp / 100,sumUp%100);
}

// 将 time_difference 存储到数组的函数
void store_time_difference(uint32_t time_difference,Key_type keyType) {
    if (current_index < MAX_SIZE) {

       if(keyType == KEY_UP){
            eventUpTrack.type=KEY_UP;
            eventUpTrack.time_diff_array[current_index] = time_difference;
            current_index++;//弹起的时候加1,因为弹起是后发生
       }else{

            eventDownTrack.type=KEY_DOWN;
            eventDownTrack.time_diff_array[current_index] = time_difference;
       }

    } else {
        printf("Store Array is Full. stop\n");
    }
}


void calculateKeyboardDelay(uint32_t testCount,uint8_t keyDown) {

   // printf("Init end_time time: %lu %lu ms\n", end_time,start_time);
   uint32_t time_difference = timer_elapsed(start_time);

    printf("Current seq - > %ld ,Time Cost: %lu ms\n",testCount, time_difference);

    // 将计算结果存储到数组
    store_time_difference(time_difference,keyDown);
}

// 判断 report 数组的前 len 个字节中是否包含指定的字节值 targetValue
bool contains_value(const uint8_t *report, uint8_t len, uint8_t targetValue) {
    for (int i = 0; i < len; i++) {
        if (report[i] == targetValue) {
            return true;  // 如果找到了 targetValue，则返回 true
        }
    }
    return false;  // 如果没有找到 targetValue，则返回 false
}

volatile uint8_t startFlag = false;
void startKeyTest(void){
    startFlag = true;
    testCount = 0;
    current_index=0;
#ifdef CONTROL_3157_IO
     gpio_set_pin_output_push_pull(CONTROL_3157_IO);
     gpio_write_pin_high(CONTROL_3157_IO);
#endif
     gpio_set_pin_output_push_pull(KB_TEST_LED);
     gpio_write_pin_high(KB_TEST_LED);
     printf("startFlag*************** is %d\n", startFlag);
}

void keyboard_report_parser_raw(hid_report_member_t const *member, uint8_t const *report, uint8_t len) {


    for (int idx = 0; idx < 8; idx++) {
        uprintf("%02X ", report[idx]);  // 以两位十六进制形式输出每个字节
    }
    testCount++;
    uprintf("\n");

    if(startFlag==false){
        // uprintf("startFlag is false, skip....");
        return;
    }

//  // 判断是否包含 0x04
//     if (contains_value(report, 8, 0x04)) {
//         testCount = 0;  // 如果包含 0x04，将 testCount 设置为 0
//         current_index=0;
//         uprintf("Report contains 0x04, resetting testCount.\n");
//     }

    if(testCount <= 204){
        if (memcmp(report, "\0\0\0\0\0\0\0\0", 8) == 0) {
            uprintf("Press up detected, will start next press down after 10ms %ld\n",testCount);
            calculateKeyboardDelay(testCount,0);
            wait_ms(10);
            start_trigger(true);

        }else{
            //从第二次捕获到keydown 按下开始计算
            if(testCount>1){
                calculateKeyboardDelay(testCount,1);
            }
            uprintf("Press down Detected, will start next press up after 10 ms %ld\n",testCount);
            wait_ms(100);
            start_trigger(false);
        }
    }else{
#ifdef CONTROL_3157_IO
        bool pin_state = gpio_read_pin(CONTROL_3157_IO);
        if(pin_state){
            uprintf("Testing is done put press up to release keyboard..\n");
            gpio_write_pin_low(CONTROL_3157_IO);
            gpio_write_pin_low(KB_TEST_LED);
        }
#endif

        //打印统计信息
        print_array();

        startFlag=false;
    }
}
