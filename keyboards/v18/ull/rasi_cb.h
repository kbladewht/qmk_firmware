
#include QMK_KEYBOARD_H

#include "print.h"

#include <stdbool.h>
#include "tusb.h"
#include "report_descriptor_parser.h"
#include "report_parser.h"
#include <stdint.h>

void start_trigger(bool pressDown);
