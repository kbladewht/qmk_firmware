#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>


typedef struct {
    uint8_t data[21]; // 每个元素的大小
    uint8_t    size;         // 当前大小
} OLEDLog;
bool log_ringbuffer_get_by_index(int index, OLEDLog* item);
