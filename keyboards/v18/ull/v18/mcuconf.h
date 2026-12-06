// Copyright 2026 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include_next <mcuconf.h>

#define RP_CORE1_START_DEFERRED TRUE

#ifndef RP_CORE1_START_OVERRIDE
#undef RP_CORE1_START
#define RP_CORE1_START TRUE
#endif

#undef RP_PLL_SYS_VCO_FREQ
#define RP_PLL_SYS_VCO_FREQ 1200000000U

#undef RP_PLL_SYS_POSTDIV1
#define RP_PLL_SYS_POSTDIV1 5U

#undef RP_PLL_SYS_POSTDIV2
#define RP_PLL_SYS_POSTDIV2 2U
