#include QMK_KEYBOARD_H
#include "quantum.h"
#include "dynamic_keymap.h"
#include "hal_pal.h"
#include "outputselect.h"
#include "report.h"
#include "bytequeue.h"
#include "interrupt_setting.h"
#include "main_master.h"


#define QF_CUSTOM_ARR_LENGTH_LOG 256
uint8_t dataArrp[QF_CUSTOM_ARR_LENGTH_LOG] ;
byteQueue_t my_queue;

uint8_t init=0;
void qf_queue_init_log(void){
    if(init){
        return;
    }
    bytequeue_init(&my_queue, dataArrp, QF_CUSTOM_ARR_LENGTH_LOG-1);
     uint8_t length_q = bytequeue_length(&my_queue);
     xprintf(" Queue length log is %d ",length_q);
     init=1;
}

void write_to_queue_log(uint8_t report){
    bytequeue_enqueue(&my_queue, report);
}

void write_to_queue_logs(const char *str) {
    // 计算字符串的长度
    size_t len = strlen(str);
    // 将字符串逐个字符写入队列中
    for (size_t i = 0; i < len; i++) {
        bytequeue_enqueue(&my_queue, str[i]);
    }
}

void write_to_queue_logs2(const char *format, ...) {
    // 定义缓冲区和可变参数列表
    char buf[256];
    va_list args;
    va_start(args, format);
    // 将格式化字符串写入缓冲区中
    vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);
    // 将缓冲区中的内容逐个字符写入队列中
    size_t len = strlen(buf);
    for (size_t i = 0; i < len; i++) {
        bytequeue_enqueue(&my_queue, buf[i]);
    }
}

uint8_t  query_one_item(void){
    qf_queue_init_log();
    uint8_t length_q = bytequeue_length(&my_queue);

    if(length_q>0){
        uint8_t ddd= bytequeue_get(&my_queue, 0);
        bytequeue_remove(&my_queue,1);
        return ddd;
    }

    return 255;
}
uint8_t dataArrp_read_log[255] ;
 uint8_t ele;
uint8_t * query_log_itemsxxx(void){
    qf_queue_init_log();
    uint8_t length_q = bytequeue_length(&my_queue);
    //xprintf("---length is %d ----", length_q);
    if(length_q==0){
        dataArrp_read_log[0]=0xFF;
        return dataArrp_read_log;
    }

     for (int i = 0; i < length_q; i++) {
       ele = bytequeue_get(&my_queue, i);
        dataArrp_read_log[i]=ele;

      // xprintf(" %x", ele);
    }
    bytequeue_remove(&my_queue,length_q);
    if(length_q>0){
        dataArrp_read_log[length_q]=0xFF;
    }


    return dataArrp_read_log;
}



void print_array_log(uint8_t *arr, int len) {
    for (int i = 0; i < len; i++) {
        xprintf("0x%x ", arr[i]);
    }
    xprintf("\n");
}
