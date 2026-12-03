#include <ch.h>
#include <hal.h>
#include <string.h>
#include "report.h"
#include "quantum_keycodes.h"


typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;



enum custom_keycodes {
    KC_BOOT_QF= QK_KB_0,
};



#define KB_LOCK     KC_LOCK_KB  // lock keyboard
#define BAU_TOG KC_USB //Manul switch

