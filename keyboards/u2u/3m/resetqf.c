// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#include <stdlib.h>
#include "hardware/clocks.h"
#include "pico/multicore.h"
#include "keyboard.h"
#include "pio_usb_ll.h"
#include "pico/stdlib.h"
#include "bootloader.h"
#include "debug.h"

#include <stdio.h>
#include <string.h>

#include "pico/bootrom.h"

#include "pio_usb.h"
#include "tusb.h"
#include "time.h"

extern void c1_main(void) ;
extern void sleep_ms(uint32_t ms);
void ttt(void) {
//    multicore_launch_core1(c1_main);
// c1_main();
  pio_usb_host_port_reset_start(0);
  // 10ms by spec. Note e.g. Windows uses ~15ms
//   sleep_ms(10);
  pio_usb_host_port_reset_end(0);
}




