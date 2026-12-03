// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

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
void                       system_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
void                       consumer_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len);
__attribute__((weak)) void vendor_report_parser(uint16_t usage_page, hid_report_member_t const *member, uint8_t const *data, uint8_t len);

bool parse_report(uint8_t interface, uint8_t const *report, uint8_t len) {
    hid_device_t const *device = get_hid_device_def(interface);

    // 假设 report 是键盘的 HID 报告数据
//     uprintf("Key States: \n");
//     for (uint16_t i = 0; i < len; i++) {
//         uprintf("Key %2x: %02x\n", i, report[i]);  // 假设每个 report[i] 代表一个键的状态
//     }
//  uprintf("Key States: end ****\n ");
//     if (device == NULL) {
//         return false;
//     }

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
    // uprintf("  logical_minimum: %d\n", member->global.logical_minimum);
    // uprintf("  report_size: %d\n", member->global.report_size);
    // uprintf("  report_count: %d\n", member->global.report_count);

    // // 打印 local 部分
    // uprintf("Local:\n");

     uint16_t usage_id = (collection->usage_page << 8) | collection->usage;
    typedef void (*parser_func_t)(hid_report_member_t const *, uint8_t const *, uint8_t);
    parser_func_t func;

    // 打印 usage_page 和 usage_id
    uprintf("usage_page: %x, usage_id: %x \n", (collection->usage_page << 8), usage_id);


    switch (usage_id) {
        case 0x0106:
            func = keyboard_report_parser;
            break;
        case 0x04e2:
            func = mouse_report_parser;
            break;
        case 0x0180:
            func = system_report_parser;
            break;
        case 0x0C01:
            func = consumer_report_parser;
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

    // uprintf("dddd\n");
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


static int16_t parse_value1(hid_report_member_t const *member, uint8_t const *data, uint16_t *bit_idx) {
    int16_t result = 0;

    uint8_t const *b             = &data[*bit_idx / 8];
    uint8_t        local_bit_idx = *bit_idx % 8;
    uint8_t        offset        = 0;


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

    return result;
}

void mouse_report_parser1(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
    mouse_parse_result_t result = {0};

    uint16_t bit_idx = 0;
    if (member != NULL) {
        uint16_t bit_idx_cur = bit_idx;
        int16_t  val         = parse_value1(member, data, &bit_idx);
        uprintf("mouse_report_parser-->is :%x ,val = %d\n", (unsigned int)usage_id,val);
        switch (usage_id) {
            case 0x00090000 ... 0x00090001: // Pointer, Buttons, mouse case xxxxx
                uprintf("mouse_report_parser-->result.button is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.button |= (val << (bit_idx_cur & 0x07));
                break;

            case 0x00010030: // Generic, X

                uprintf("mouse_report_parser-->result.x is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.x = val;
                break;

            case 0x00010031: // Generic, Y

                uprintf("mouse_report_parser-->result.Y is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.y = val;
                break;

            case 0x00010038: // Generic, Wheel

                uprintf("mouse_report_parser-->result.V is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.v = val;
                break;

            case 0x000C0238: // Consumer, AC Pan
              uprintf("mouse_report_parser-->result.H is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.h = val;
                break;

            case 0xFF000000: // SlimBlade, Button 3,4
                result.button |= (val << ((bit_idx_cur + 2) & 0x0F));
                break;

            default:
               uprintf("mouse_report_parser-->result.undefined is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.undefined |= (val << (bit_idx_cur & 0x0F));
                break;
        }

        member = member->next;
    }

    mouse_report_hook(&result);
}


void mouse_report_parser(hid_report_member_t const *member, uint8_t const *data, uint8_t len) {
    mouse_parse_result_t result = {0};
 uprintf("xxxxxxxxxxxxxxx--\n");
    uint16_t bit_idx = 0;
    while (member != NULL) {
        uint32_t usage_id = (((uint32_t)member->global.usage_page) << 16) | member->local.usage;
         uprintf("mouse_report_parser-->is :%x ,\n", (unsigned int)usage_id);
        // uint16_t      usage_id = (collection->usage_page << 8) | collection->usage;
        uint16_t bit_idx_cur = bit_idx;
        int16_t  val         = parse_value(member, data, &bit_idx);
        uprintf("mouse_report_parser-->is :%x ,val = %d\n", (unsigned int)usage_id,val);
        switch (usage_id) {
            case 0x00090000 ... 0x00090001: // Pointer, Buttons, mouse case xxxxx
                uprintf("mouse_report_parser-->result.button is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.button |= (val << (bit_idx_cur & 0x07));
                break;

            case 0x00010030: // Generic, X

                uprintf("mouse_report_parser-->result.x is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.x = val;
                break;

            case 0x00010031: // Generic, Y

                uprintf("mouse_report_parser-->result.Y is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.y = val;
                break;

            case 0x00010038: // Generic, Wheel

                uprintf("mouse_report_parser-->result.V is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.v = val;
                break;

            case 0x000C0238: // Consumer, AC Pan
              uprintf("mouse_report_parser-->result.H is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.h = val;
                break;

            case 0xFF000000: // SlimBlade, Button 3,4
                result.button |= (val << ((bit_idx_cur + 2) & 0x0F));
                break;

            default:
               uprintf("mouse_report_parser-->result.undefined is :%x ,val = %d\n", (unsigned int)usage_id,val);
                result.undefined |= (val << (bit_idx_cur & 0x0F));
                break;
        }

        member = member->next;
    }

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
