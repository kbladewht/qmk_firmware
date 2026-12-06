// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdbool.h>

extern volatile bool c1_clock_ready;

void rp_core1_start_deferred(void);
void c1_main_task(void);
void c1_usbh(void);
void c1_start_timer(void);