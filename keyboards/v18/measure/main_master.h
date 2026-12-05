#include <ch.h>
#include <hal.h>
#include <string.h>
#include "report.h"
#include "quantum_keycodes.h"


typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;



enum custom_keycodes {
    KC_ALT_TAB= QK_KB_0,
    KC_SELECT_ALL,
    KC_DFU_QF
};



#define KB_LOCK     KC_LOCK_KB  // lock keyboard
#define BAU_TOG KC_USB //Manul switch

void send_keyboard_qf(report_keyboard_t *report);
void send_keyboard(report_keyboard_t *report);
void send_extra_qf(report_extra_t *report) ;
void send_extra(report_extra_t *report) ;

void send_consumer_qf(uint16_t report);
void send_consumer(uint16_t report);
void send_system_qf(uint16_t report) ;
void send_system(uint16_t report) ;
void send_mouse_qf(report_mouse_t *report);
void send_mouse(report_mouse_t *report);
void send_battery(u8 report);
