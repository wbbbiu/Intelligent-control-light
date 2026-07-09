#ifndef USART_CONTEXT_H
#define USART_CONTEXT_H

#include "Usart_Base.h"
#define DMA_READ 1
#define USART_DMA_BUF_SIZE 1024
#ifdef RECV_NVIC
typedef struct Usart_context{
    uint8_t buf1[128];
    uint8_t buf2[128];
    uint8_t flag:2;
    uint8_t mode:6;
    uint8_t write_index;
    uint8_t cur_len;
}Usart_context; 
uint8_t Usart_Context_Read(uint8_t **buf);
void usart_context_init(Usart_Device *device);
uint8_t Usart_Context_IsComplete(void);
#endif

#endif