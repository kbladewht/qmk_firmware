// Copyright 2023 sekigon-gonnoc
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include_next <mcuconf.h>

#ifndef RP_CORE1_START_OVERRIDE
#undef RP_CORE1_START
#define RP_CORE1_START TRUE
#endif

#ifndef RP_EFL_XIP_SAFETY_OVERRIDE
#undef RP_EFL_XIP_SAFETY
#define RP_EFL_XIP_SAFETY RP_EFL_XIP_SAFETY_LOCKOUT
#endif

// #undef RP_SIO_USE_UART0
// #define RP_SIO_USE_UART0 TRUE
// #undef RP_SIO_USE_UART1
// #define RP_SIO_USE_UART1 TRUE


// #undef RP_I2C_USE_I2C0
// #define RP_I2C_USE_I2C0                     TRUE
