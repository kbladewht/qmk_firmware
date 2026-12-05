// Copyright 2022 Yoichiro Tanaka (@yoichiro)
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// #define HAL_USE_SIO TRUE
// #define HAL_USE_I2C TRUE

#include_next <halconf.h>
#define SIO_USE_SYNCHRONIZATION        TRUE
#define SIO_USE_STREAMS_INTERFACE      TRUE
