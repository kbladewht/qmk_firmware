#pragma once

/*
 * Diagnostic build: keep SMP/core1 enabled, but use the same flash safety
 * mode as the working onekey firmware (no ChibiOS XIP lockout).
 */
#define RP_EFL_XIP_SAFETY_OVERRIDE
#define RP_EFL_XIP_SAFETY RP_EFL_XIP_SAFETY_NONE
