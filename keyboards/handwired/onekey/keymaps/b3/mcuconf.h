#pragma once

#include_next <mcuconf.h>

#undef RP_CORE1_START
#define RP_CORE1_START TRUE

#undef RP_EFL_XIP_SAFETY
#define RP_EFL_XIP_SAFETY RP_EFL_XIP_SAFETY_LOCKOUT
