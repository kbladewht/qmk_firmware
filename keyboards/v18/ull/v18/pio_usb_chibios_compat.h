#pragma once

#include "pico/platform.h"

#undef __not_in_flash_func
#undef __time_critical_func
#undef __no_inline_not_in_flash_func

#define __not_in_flash_func(func_name) \
    __attribute__((section(".ram0_init." #func_name))) func_name
#define __time_critical_func(func_name) __not_in_flash_func(func_name)
#define __no_inline_not_in_flash_func(func_name) \
    __attribute__((noinline)) __not_in_flash_func(func_name)
