// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later
#include QMK_KEYBOARD_H
#include "report_parser.h"
#include "report_descriptor_parser.h"

#include <stddef.h>
#include "print.h"

#define LEN(x) (sizeof(x) / sizeof(x[0]))

typedef struct {
    uint8_t usage_page;
    uint8_t usage;
    void    (*parser)(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
} report_parser_table_t;

void                       keyboard_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
void                       mouse_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
void                       mouse_report_parser_thinkpad(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
void                       system_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
void                       consumer_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
__attribute__((weak)) void vendor_report_parser(uint16_t usage_page, hid_report_member_t const *member, uint8_t const *data, uint8_t len);

bool parse_report(uint8_t interface, uint8_t *report, uint8_t len) {
    hid_device_t const *device = get_hid_device_def(interface);

    // 假设 report 是键盘的 HID 报告数据
    uprintf("Key States: \n");
    for (uint16_t i = 0; i < len; i++) {
        uprintf("Key %2x: %02x\n", i, report[i]);  // 假设每个 report[i] 代表一个键的状态
    }
//  uprintf("Key States: end ****\n ");
//     if (device == NULL) {
//         return false;
//     }

#ifdef QF_KEY_QA
    bool has_q = false;
    bool has_a = false;
    int empty_slot = -1;

    // 检查按键数组 (report[2] 到 report[7])
    for (int i = 2; i < 8 && i < len; i++) {
        uint8_t key = report[i];
        if (key == 0x14) has_q = true;      // Q
        if (key == 0x04) has_a = true;      // A
        if (key == 0 && empty_slot == -1) empty_slot = i;
    }

    // Q 按下但没有 A，且有空位 -> 自动补 A
    if (has_q && !has_a && empty_slot != -1) {
        report[empty_slot] = 0x04;  // 直接修改原 report，插入 A
        uprintf("Auto-added A key at slot %d\n", empty_slot);
    }
#endif

    hid_id_collection_t const *collection = device->id_collection;

    if (collection->id != 0) {
        while (collection != NULL && report[0] != collection->id) {
            collection = collection->next;
        }

        if (collection != NULL) {
            report = &report[1];
            len--;
        }
    }

    if (collection == NULL) {
        return false;
    }

    hid_report_member_t const *member = collection->report_def_start;

//print



    if (member == NULL) {
        return false;
    }

    uprintf("  member->global.report_size: %d\n", member->global.report_size);
    uprintf("  member->local.logical_minimum: %d\n", member->global.logical_minimum);
    uprintf("  logical_minimum: %d\n", member->global.logical_minimum);
    uprintf("  report_size: %d\n", member->global.report_size);
    uprintf("  report_count: %d\n", member->global.report_count);

    // // 打印 local 部分
    // uprintf("Local:\n");

     uint16_t usage_id = (collection->usage_page << 8) | collection->usage;
    typedef void (*parser_func_t)(hid_report_member_t const *, uint8_t const *, uint8_t);
    parser_func_t func;

    // 打印 usage_page 和 usage_id
    //  uprintf("usage_page: %x, usage_id: %x \n", (collection->usage_page << 8), usage_id);

    //  uprintf("usage_page: %x, usage_id: %x\n", collection->usage_page, usage_id);


    switch (usage_id) {
        case 0x0106:
            func = keyboard_report_parser;
            break;
        case 0x0102:
            func = mouse_report_parser;
            break;
        case 0x04eb:
            func = mouse_report_parser_thinkpad;
            break;
        case 0x0180:
            func = system_report_parser;
            break;
        case 0x0C01:
            func = consumer_report_parser;
            break;
        case 0x0105:  // 🎮 Gamepad / Joystick
            uprintf("usage_pagexxx: %x, xxxusage_id: %x\n", collection->usage_page, usage_id);
            extern void joystick_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
            func = joystick_report_parser;
            break;
        default:
            vendor_report_parser(collection->usage_page, member, report, len);
            return false;
            break;
    }

    func(member, report, len);

    return true;
}

extern void keyboard_report_parser_raw(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
void keyboard_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {

    //  uprintf("dddd\n");
    keyboard_report_parser_raw(member, data, len);

    keyboard_parse_result_t result = {0};

    while (member != NULL) {
        uint16_t bit_idx = 0;
        if (member->global.usage_page == 0x07) {
            if (member->global.report_size == 1) {
                for (int idx = 0; idx < member->global.report_count; idx++) {
                    if (*data & (1 << (bit_idx & 0x07))) {
                        uint8_t keycode = bit_idx + member->local.usage_minimum;
                        result.bits[keycode >> 3] |= (1 << (keycode & 0x07));
                    }

                    bit_idx++;

                    if ((bit_idx & 0x7) == 0) {
                        data++;
                        len--;
                    }
                }
            } else if (member->global.report_size == 8) {
                for (int idx = 0; idx < member->global.report_count; idx++) {
                    if (*data != 0) {
                        uint8_t keycode = *data + member->local.usage_minimum;
                        result.bits[keycode >> 3] |= (1 << (keycode & 0x07));
                    }
                    data++;
                    len--;
                }
            }
        }

        member = member->next;
    }


    keyboard_report_hook(&result);
}

bool report_parser_boot_keyboard(uint8_t const *report, uint8_t report_len) {
    const uint8_t BOOT_KEYBOARD_REPORT_LEN     = 8;
    const uint8_t BOOT_KEYBOARD_REPORT_KEY_LEN = 6;

    // 检查报告长度是否正确
    if (report_len == BOOT_KEYBOARD_REPORT_LEN) {
        keyboard_parse_result_t result = {0};

        // 解析修饰键
        for (int bit = 0; bit < 8; bit++) {
            if (report[0] & (1 << bit)) {
                /*
                uint8_t keycode = bit + 0xe0;
                这里计算出修饰键的键码（keycode）。修饰键的键码范围是 0xe0 到 0xe7，其中：

                0xe0 对应左 Ctrl
                0xe1 对应左 Shift
                ... 通过 bit + 0xe0，得出每个修饰键的具体键码。
                */
                uint8_t keycode = bit + 0xe0;

                /*
                keycode >> 3：

                这是将 keycode 右移 3 位，也就是将 keycode 除以 8，目的是找到在 result.bits 数组中的哪个字节存储这个按键的状态。
                因为每个字节有 8 位，keycode >> 3 用来确定存储该按键状态的字节索引。
                */
                result.bits[keycode >> 3] |= (1 << (keycode & 0x07));
            }
        }

        // 解析普通键
        for (int idx = 0; idx < BOOT_KEYBOARD_REPORT_KEY_LEN; idx++) {
            uint8_t keycode = report[idx + 2];
            if (keycode != 0) {
                result.bits[keycode >> 3] |= (1 << (keycode & 0x07));
            }
        }

        // 调用键盘报告钩子函数
        /*
        uint8_t report[8] = {0x02, 0x00, 0x04, 0x14, 0x00, 0x00, 0x00, 0x00};
        result.bits =?

        result.bits = {
            0b00010000,  // 第4位对应键码0x04 (A键)
            0b00000000,  // 未使用
            0b00010000,  // 第4位对应键码0x14 (Q键)
            0b00000000,  // 未使用
            0b00000000,  // 未使用
            0b00000000,  // 未使用
            0b00000000,  // 未使用
            0b00000000,  // 未使用
            0b00000000,  // 未使用
            0b00000000,  // 未使用
            ...
            0b00000010   // 第1位对应键码0xe1 (左Shift)
        };

        result.bits = {
            0b00010000,  // 二进制 -> 0x10
            0b00000000,  // 二进制 -> 0x00
            0b00010000,  // 二进制 -> 0x10
            0b00000000,  // 二进制 -> 0x00
            0b00000000,  // 二进制 -> 0x00
            0b00000000,  // 二进制 -> 0x00
            0b00000000,  // 二进制 -> 0x00
            0b00000000,  // 二进制 -> 0x00
            0b00000000,  // 二进制 -> 0x00
            0b00000000,  // 二进制 -> 0x00
            ...
            0b00000010   // 二进制 -> 0x02
        };
        */
        keyboard_report_hook(&result);

        return true;
    }

    return false;
}

static int16_t parse_value(hid_report_member_t const *member, uint8_t const *data, uint16_t *bit_idx) {
    int16_t result = 0;

    uint8_t const *b             = &data[*bit_idx / 8];
    uint8_t        local_bit_idx = *bit_idx % 8;
    uint8_t        offset        = 0;

    if (member != NULL) {
        for (uint8_t idx = 0; idx < member->global.report_count; idx++) {
            for (uint8_t dst_bit_idx = 0; dst_bit_idx < member->global.report_size; dst_bit_idx++) {
                if (*b & (1 << local_bit_idx)) {
                    result |= (1 << offset);
                }
                offset++;
                (*bit_idx)++;

                if (++local_bit_idx == 8) {
                    local_bit_idx = 0;
                    b++;
                }
            }
        }

        if (member->global.report_size != 1) {
            if (result & (1 << (member->global.report_size - 1))) {
                result |= ~((1 << member->global.report_size) - 1);
            }

            if (member->local.usage_maximum != 0) {
                result += member->local.usage_minimum - member->global.logical_minimum;
            }
            // TODO: physical min, max
        }
    }

    return result;
}

void mouse_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
    mouse_parse_result_t result = {0};

    uint16_t bit_idx = 0;

    while (member != NULL) {
        uint32_t usage_id = (((uint32_t)member->global.usage_page) << 16) | member->local.usage;
        // uprintf("mouse_report_parser-->is :%x ,\n", (unsigned int)usage_id);
        // uint16_t      usage_id = (collection->usage_page << 8) | collection->usage;

        uint16_t bit_idx_cur = bit_idx;
        int16_t  val         = parse_value(member, data, &bit_idx);
       // uprintf("\n before 000-->raw is :%x ,val = %d\n", (unsigned int)usage_id,val);
        //uprintf("mouse_report_parser-->is :%x ,val = %d\n", (unsigned int)usage_id,val);
        switch (usage_id) {
            case 0x00090000: // Pointer, Buttons, mouse case xxxxx
                // if(val !=0){

                result.button |= (val << (bit_idx_cur & 0x07));
                 uprintf("\n mouse_report_parser9000-->result.button is %d, :%x ,val .= %d\n", result.button,(unsigned int)usage_id,val);
                // }
                break;
            case 0x00090001: // Pointer, Buttons, mouse case xxxxx
                // if(val !=0){
                result.button |= (val << (bit_idx_cur & 0x07));
                //  uprintf("\n mouse_report_parser9001-->result.button is %d, :%x ,val = %d\n", result.button,(unsigned int)usage_id,val);
                // }
                break;
            case 0x00090002: // Pointer, Buttons, mouse case xxxxx
                // if(val !=0){

                result.button |= (val << (bit_idx_cur & 0x07));
                 uprintf("\n mouse_report_parser9002-->result.button is %d, :%x ,val = %d\n", result.button,(unsigned int)usage_id,val);
                // }
                break;
            case 0x00010030: // Generic, X
//  if(val !=0){
                //uprintf("mouse_report_parser-->result.x is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.x = val;
//  }
                break;

            case 0x00010031: // Generic, Y
//  if(val !=0){
               // uprintf("mouse_report_parser-->result.Y is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.y = val;
//  }
                break;

            case 0x00010038: // Generic, Wheel
                // if(val !=0){
                //   uprintf("38-->result.V is :%x ,val = %d\n", (unsigned int)usage_id,val);
                // }
                result.v = val;
                break;

            case 0x000C0238: // Consumer, AC Pan
                if(val !=0){
                    uprintf("mouse_report_parser238-->result.H is :%x ,val = %d\n", (unsigned int)usage_id,val);
                }
                result.h = val;

                break;

            case 0xFF000000: // SlimBlade, Button 3,4
               uprintf("SlimBlade, Button 3,4-->result.H is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.button |= (val << ((bit_idx_cur + 2) & 0x0F));
                break;

            default:
               uprintf("*result.undefined is :%x ,val = %d\n", (unsigned int)usage_id,val);
               result.undefined |= (val << (bit_idx_cur & 0x0F));
                break;
        }

        member = member->next;
    }

    if(result.button == 9 ){
        result.button = 1;
    }
    if(result.button == 10 ){
        result.button = 2;
    }
     if(result.button == 12 ){
        result.button = 4;
    }
    if(result.button == 8 || result.button == 24 || result.button == 40 || result.button == 56){
        xprintf(" bbbbb result.button is :%d ,val = %d\n", result.button, result.button);
        result.button = 0;
    }

    if(result.button == 25 || result.button == 41 ){
        xprintf(" bbbbb result.button is :%d ,val = %d\n", result.button, result.button);
        result.button = 1;
    }
    // ...existing code...
    // xprintf(" final: b=%d, v=%d, h=%d, undefined=%d\n",
   // xprintf(" final: b=%d, v=%d, h=%d\n",
    // result.button, result.v, result.h);

    mouse_report_hook(&result);
}


void mouse_report_parser_unify(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
    mouse_parse_result_t result = {0};

    uint8_t curIndex = 0;
     wait_ms(1);
        //  uprintf("Key0  %d\n",  data[0]);
         wait_ms(1);

        if(data[0] > 0x00){
            uprintf("button clicked %d \n ",data[0]);
           result.button =data[0];
        }
  wait_ms(1);
        //uprintf("Key1  %02x,   %02x \n",  data[1],(data[1] & 0xF0));


 xprintf("\n");
        for (size_t i = 0; i < len; i++) {
            xprintf("0x%02x ", data[i]);  // 以 2 位十六进制格式打印每个元素
        }
 xprintf("\n");
        curIndex = 2;

        uint8_t moveflagx = data[curIndex+1] & 0x0F;
        if (moveflagx == 0x0F) {
            int16_t val = data[curIndex]-0xFF-1;
          //  uprintf("k2 left %02x value is %d \n",moveflagx,val);
            result.x = val;
        }

        if (moveflagx == 0x00) {
            uint8_t val = data[curIndex];
            if(val>0){
               // uprintf("k2 F right %02x value is %d\n",moveflagx,val);
                result.x = val;
            }

        }

         wait_ms(1);

        curIndex = 3;
//data[4] is flag ,ff is up, 00 is down ,xf ,x is the value
        uint8_t moveflag1 = data[curIndex+1] & 0xF0;
        if (moveflag1 == 0xF0) {
            int16_t val0 = ((data[curIndex+1] & 0x0F)) - 0x0F; // 假设 val0 现在是 -6
            val0 = val0 << 4; // 左移一位
            int16_t val1 = ((data[curIndex] & 0xF0) >> 4) - 0x10;
            // uprintf("key3 up val 1 + val2 %d,%d \n",val0,val1);
            uprintf("key3 up %02x value is %d \n",moveflag1,val0+val1);
            result.y = val0+val1;
        }

        if (moveflag1 == 0x00) {
            int16_t val0 = ((data[curIndex+1] & 0x0F)); // 假设 val0 现在是 -6
            val0 = val0 << 4; // 左4位
            int16_t val1 = ((data[curIndex] & 0xF0) >> 4);

           if((val0+val1) >0 ){
                 uprintf("key3 down %02x value is %d\n",moveflag1,val0+val1);
                    result.y = val0+val1;
           }

        }

        // xprintf("**************Mouse report**********\n");

 mouse_parse_result_t const *report = &result;
        xprintf("\n");
        wait_ms(1);
        xprintf("b:%d ", report->button);
        xprintf("x:%d ", report->x);
        xprintf("y:%d ", report->y);
        xprintf("v:%d ", report->v);
        xprintf("h:%d \n", report->h);

        wait_ms(1);
    mouse_report_hook(&result);
}
void mouse_report_parser_thinkpad(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
     mouse_parse_result_t result = {0};

    // // uint8_t curIndex = 0;
    //  wait_ms(1);
    //     //  uprintf("Key0  %d\n",  data[0]);
    //      wait_ms(1);

        // if(data[0] == 0x10 || ){
            uprintf("button clicked %d \n ",data[1]);
           result.button =data[1];
        // }
  wait_ms(1);
        //uprintf("Key1  %02x,   %02x \n",  data[1],(data[1] & 0xF0));


 xprintf("\n");
        for (size_t i = 0; i < len; i++) {
            xprintf("0x%02x ", data[i]);  // 以 2 位十六进制格式打印每个元素
        }
 xprintf("\n");
        // curIndex = 2;

        uint8_t moveflagx = data[2];
        if (moveflagx != 0x00) {
            // int16_t val = data[curIndex]-0xFF-1;
           uint8_t highx = ((data[2] & 0xF0) >> 4);
           uint8_t lowx = ((data[2] & 0x0F) );
           if(highx > 0x08){
                int16_t highleft = highx - 0x0F;
                highleft = highleft << 4;
                int16_t lowxleft = lowx - 0x10;
                uprintf("k2 left %02x value is %d %d \n",moveflagx,highleft,lowxleft);
                result.x = highleft+lowxleft;
           }

            if(highx < 0x08){
                int16_t highleft = highx << 4;
                int16_t lowxleft = lowx;
                uprintf("k2 right %02x value is %d %d \n",moveflagx,highleft,lowxleft);
                result.x = highleft+lowxleft;
           }

        }

          uint8_t moveflagy = data[3];
        if (moveflagy != 0x00) {
            // int16_t val = data[curIndex]-0xFF-1;
           uint8_t highx = ((data[3] & 0xF0) >> 4);
           uint8_t lowx = ((data[3] & 0x0F) );
           if(highx > 0x08){
                int16_t highleft = highx - 0x0F;
                highleft = highleft << 4;
                int16_t lowxleft = lowx - 0x10;
                uprintf("k2 up %02x value is %d %d \n",moveflagy,highleft,lowxleft);
                result.y = highleft+lowxleft;
           }

            if(highx < 0x08){
                int16_t highleft = highx << 4;
                int16_t lowxleft = lowx;
                uprintf("k2 down %02x value is %d %d \n",moveflagy,highleft,lowxleft);
                result.y = highleft+lowxleft;
           }

        }

        // if (moveflagx == 0x00) {
        //     uint8_t val = data[curIndex];
        //     if(val>0){
        //        // uprintf("k2 F right %02x value is %d\n",moveflagx,val);
        //         result.x = val;
        //     }

        // }

//          wait_ms(1);

//         curIndex = 3;
// //data[4] is flag ,ff is up, 00 is down ,xf ,x is the value
//         uint8_t moveflag1 = data[curIndex+1] & 0xF0;
//         if (moveflag1 == 0xF0) {
//             int16_t val0 = ((data[curIndex+1] & 0x0F)) - 0x0F; // 假设 val0 现在是 -6
//             val0 = val0 << 4; // 左移一位
//             int16_t val1 = ((data[curIndex] & 0xF0) >> 4) - 0x10;
//             // uprintf("key3 up val 1 + val2 %d,%d \n",val0,val1);
//             uprintf("key3 up %02x value is %d \n",moveflag1,val0+val1);
//             result.y = val0+val1;
//         }

//         if (moveflag1 == 0x00) {
//             int16_t val0 = ((data[curIndex+1] & 0x0F)); // 假设 val0 现在是 -6
//             val0 = val0 << 4; // 左4位
//             int16_t val1 = ((data[curIndex] & 0xF0) >> 4);

//            if((val0+val1) >0 ){
//                  uprintf("key3 down %02x value is %d\n",moveflag1,val0+val1);
//                     result.y = val0+val1;
//            }

//         }

        // xprintf("**************Mouse report**********\n");

 mouse_parse_result_t const *report = &result;
        xprintf("\n");
        wait_ms(1);
        xprintf("b:%d ", report->button);

        xprintf("x:%d ", report->x);
        xprintf("y:%d ", report->y);
        xprintf("v:%d ", report->v);
        xprintf("h:%d \n", report->h);

        wait_ms(1);
    mouse_report_hook(&result);
}

void system_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
    uint16_t result  = 0;
    uint16_t bit_idx = 0;

    while (member != NULL) {
        result = parse_value(member, data, &bit_idx);

        if (result != 0) {
            if (member->global.report_size == 1) {
                system_report_hook(member->local.usage);
            } else {
                system_report_hook(result);
            }
        }

        member = member->next;
    }
}

void consumer_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
    uint16_t result;
    uint16_t bit_idx = 0;

    while (member != NULL) {
        result = parse_value(member, data, &bit_idx);

        if (result != 0) {
            if (member->global.report_size == 1) {
                consumer_report_hook(member->local.usage);
            } else {
                consumer_report_hook(result);
            }
        }

        member = member->next;
    }
}

void joystick_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
    // uint16_t result;
    // uint16_t bit_idx = 0;

   uprintf("joystick_report_parser called\n");

}

