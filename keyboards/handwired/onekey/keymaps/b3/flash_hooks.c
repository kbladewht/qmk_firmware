#include <stdbool.h>

extern void c1_before_flash_operation(void);
extern void c1_after_flash_operation(void);

bool backing_store_lock(void) {
    c1_after_flash_operation();
    return true;
}

bool backing_store_unlock(void) {
    c1_before_flash_operation();
    return true;
}
