#ifndef IOT_USART_H
#define IOT_USART_H
#include "IoT_Protocol.h"
#include "Usart_Func.h"
#include "config.h"
#include "string.h"
typedef struct IoT_Usart_t {
    UsartFunc_t usart_func;
    IoT_Protocol_Buf_t protocol;
    void (*frame_handler)(IoT_Protocol_Frame_t* frame);
    void* frame_handler_arg;
} IoT_Usart_t;
void IoT_NewDataPush(IoT_Usart_t* iot);

#endif