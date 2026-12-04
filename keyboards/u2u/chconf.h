#pragma once

#include_next <chconf.h>

#ifndef CH_CFG_SMP_MODE_OVERRIDE
#undef CH_CFG_SMP_MODE
#define CH_CFG_SMP_MODE TRUE
#endif
