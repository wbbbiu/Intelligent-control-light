#include "IoT_Usart.h"

void IoT_NewDataPush(IoT_Usart_t* iot) {
    UsartFunc_t* usart_func = &iot->usart_func;
    Dma_Arg* dma_arg = &usart_func->rx_dma_arg;

    // 1. 获取当前 DMA 写入位置
    uint16_t now_pos =
        dma_arg->dma_buf_size - DMA_GetCurrDataCounter(dma_arg->dma_stream);
    uint8_t* dma_buf = (uint8_t*)dma_arg->dma_mem_addr;

    // 如果读写指针重合，说明没有新数据
    if (now_pos == usart_func->last_read_pos) {
        return;
    }

    // 正常情况：写入位置在读取位置之后（没有回绕）
    if (now_pos > usart_func->last_read_pos) {
        for (int i = usart_func->last_read_pos; i < now_pos; i++) {
            IoT_Protocol_InputByte(&iot->protocol, dma_buf[i]);
        }
    }
    // 环形回绕情况：写入位置已经跑到了读取位置的前面
    else {
        // 把缓冲区后半段（从 last_read_pos 到末尾）的数据读完
        for (int i = usart_func->last_read_pos; i < (int)dma_arg->dma_buf_size;
             i++) {
            IoT_Protocol_InputByte(&iot->protocol, dma_buf[i]);
        }
        // 把缓冲区前半段（从 0 到 now_pos）的数据读完
        for (int i = 0; i < now_pos; i++) {
            IoT_Protocol_InputByte(&iot->protocol, dma_buf[i]);
        }
    }

    // 5. 更新上一次读取位置
    usart_func->last_read_pos = now_pos;
}
