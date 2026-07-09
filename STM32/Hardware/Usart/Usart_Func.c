#include "Usart_Func.h"

#include <stdint.h>
#include <string.h>

#include "Usart_Base.h"
#include "core_cmInstr.h"
#include "stm32f4xx.h"
#include "stm32f4xx_dma.h"
#include "stm32f4xx_usart.h"
#include "use.h"

static const struct {
    uint32_t tc_flag;
    uint32_t te_flag;
    uint32_t hc_flag;
} stream_map[] = {
    {DMA_FLAG_TCIF0, DMA_FLAG_TEIF0, DMA_FLAG_HTIF0},
    {DMA_FLAG_TCIF1, DMA_FLAG_TEIF1, DMA_FLAG_HTIF1},
    {DMA_FLAG_TCIF2, DMA_FLAG_TEIF2, DMA_FLAG_HTIF2},
    {DMA_FLAG_TCIF3, DMA_FLAG_TEIF3, DMA_FLAG_HTIF3},
    {DMA_FLAG_TCIF4, DMA_FLAG_TEIF4, DMA_FLAG_HTIF4},
    {DMA_FLAG_TCIF5, DMA_FLAG_TEIF5, DMA_FLAG_HTIF5},
    {DMA_FLAG_TCIF6, DMA_FLAG_TEIF6, DMA_FLAG_HTIF6},
    {DMA_FLAG_TCIF7, DMA_FLAG_TEIF7, DMA_FLAG_HTIF7},
};

static inline uint32_t GetDmaStreamFlag(DMA_Stream_TypeDef* stream) {
    uint32_t base = (uint32_t)stream;
    uint32_t stream_index = (base - (uint32_t)DMA1_Stream0) / 0x18;
    uint32_t ret = stream_map[stream_index].hc_flag |
                   stream_map[stream_index].te_flag |
                   stream_map[stream_index].tc_flag;
    return ret;
}
// 初始化串口DMA接收
static void UsartDMA_RX_Init(Usart_Device* usart, const Dma_Arg* rx_dma_arg) {
    DMA_InitTypeDef INIT;
    DMA_StructInit(&INIT);
    // DMA基本配置
    INIT.DMA_BufferSize = rx_dma_arg->dma_buf_size;  // DMA缓冲区大小
    INIT.DMA_Channel = rx_dma_arg->channel;          // 设定通道
    INIT.DMA_DIR = DMA_DIR_PeripheralToMemory;       // 数据搬运方向
    INIT.DMA_Priority = DMA_Priority_High;           // DMA优先级设置为高
    INIT.DMA_Mode = DMA_Mode_Circular;               // DMA模式设置为循环模式
    // DMA内存配置
    INIT.DMA_Memory0BaseAddr = (uint32_t)rx_dma_arg->dma_mem_addr;
    INIT.DMA_MemoryDataSize =
        DMA_MemoryDataSize_Byte;  // 内存数据大小一个字节按照串口大小
    INIT.DMA_MemoryInc = DMA_MemoryInc_Enable;  // 内存地址自动递增
    // DMA外设配置
    INIT.DMA_PeripheralBaseAddr = rx_dma_arg->dma_periph_addr;  // 外设地址
    INIT.DMA_PeripheralDataSize =
        DMA_PeripheralDataSize_Byte;  // 外设数据大小一个字节按照串口大小
    INIT.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  // 外设地址不递增

    DMA_Init(rx_dma_arg->dma_stream, &INIT);
    USART_DMACmd(usart->usart, USART_DMAReq_Rx, ENABLE);
    DMA_Cmd(rx_dma_arg->dma_stream, ENABLE);
}
// 初始化串口DMA发送
void UsartDMA_TX_Init(Usart_Device* usart, const Dma_Arg* tx_dma_arg) {
    DMA_InitTypeDef INIT;
    DMA_StructInit(&INIT);
    // DMA基本配置
    INIT.DMA_BufferSize = tx_dma_arg->dma_buf_size;  // DMA缓冲区大小
    INIT.DMA_Channel = tx_dma_arg->channel;          // 设定通道
    INIT.DMA_DIR = DMA_DIR_MemoryToPeripheral;       // 数据搬运方向
    INIT.DMA_Priority = DMA_Priority_High;           // DMA优先级设置为高
    INIT.DMA_Mode = DMA_Mode_Normal;                 // DMA模式设置为普通模式
    // DMA内存配置
    INIT.DMA_Memory0BaseAddr = (uint32_t)tx_dma_arg->dma_mem_addr;
    INIT.DMA_MemoryDataSize =
        DMA_MemoryDataSize_Byte;  // 内存数据大小一个字节按照串口大小
    INIT.DMA_MemoryInc = DMA_MemoryInc_Enable;  // 内存地址自动递增
    // DMA外设配置
    INIT.DMA_PeripheralBaseAddr = tx_dma_arg->dma_periph_addr;  // 外设地址
    INIT.DMA_PeripheralDataSize =
        DMA_PeripheralDataSize_Byte;  // 外设数据大小一个字节按照串口大小
    INIT.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  // 外设地址不递增

    DMA_Init(tx_dma_arg->dma_stream, &INIT);
    USART_DMACmd(usart->usart, USART_DMAReq_Tx, ENABLE);
}
static inline void Usart_Send_End(void* usart_func) {
    UsartFunc_t* usart_func_ptr = (UsartFunc_t*)usart_func;
    usart_func_ptr->tc_done = 1;
}
UsartFunc_t* UsartFunc_Init(UsartFunc_t* usart_func, void (*idle_cb)(void* arg),
                            void* arg, UsartFunc_Config* config) {
    if (usart_func == NULL || config == NULL) {
        return NULL;
    }
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    // 串口基本功能初始化
    usart_base_init(&usart_func->usart, &config->usart_config);
    Usart_Device* usart = &usart_func->usart;
    // 串口DMA初始化
    UsartDMA_RX_Init(usart, &config->rx_dma_arg);
    UsartDMA_TX_Init(usart, &config->tx_dma_arg);

    // 串口中断初始化,注册发送完成回调函数,空闲回调函数
    usart_tc_cb_register(usart, Usart_Send_End, usart_func);
    usart_idle_cb_register(usart, idle_cb, arg);

    // 串口结构体初始化
    usart_func->idle_cb = idle_cb;
    usart_func->arg = arg;
    usart_func->tc_done = 1;  // 初始化时设置为1,第一次发送是不需要等待的
    usart_func->rx_dma_arg = config->rx_dma_arg;
    usart_func->tx_dma_arg = config->tx_dma_arg;
    return usart_func;
}
int UsartFunc_Send(UsartFunc_t* usart_func, uint8_t* data, uint16_t len) {
    if (usart_func == NULL || data == NULL) {
        return -1;
    }

    if (len == 0) {
        return 0;
    }
    uint16_t timeout = 0;
    // 等待上一个发送完成
    while (usart_func->tc_done == 0 && timeout < 100) {
        __WFI();
        timeout++;
    }
    if (timeout >= 100) {
        return -1;
    }
    // print_str(0, 2, "send");
    //  先关闭发送中断,避免未发送时TC标志影响再次触发TC中断函数
    USART_ITConfig(usart_func->usart.usart, USART_IT_TC, DISABLE);
    USART_ClearITPendingBit(usart_func->usart.usart, USART_IT_TC);
    // 设置发送完成标志为0,等待发送完成
    usart_func->tc_done = 0;
    // 将数据复制到DMA缓冲区
    memcpy((uint8_t*)usart_func->tx_dma_arg.dma_mem_addr, data, len);

    // 新的发送内容,重新配置DMA,先关闭后配置
    DMA_Cmd(usart_func->tx_dma_arg.dma_stream, DISABLE);
    while (DMA_GetCmdStatus(usart_func->tx_dma_arg.dma_stream) == ENABLE);
    DMA_ClearFlag(usart_func->tx_dma_arg.dma_stream,
                  GetDmaStreamFlag(usart_func->tx_dma_arg.dma_stream));
    DMA_SetCurrDataCounter(usart_func->tx_dma_arg.dma_stream, len);

    DMA_Cmd(usart_func->tx_dma_arg.dma_stream, ENABLE);
    USART_ITConfig(usart_func->usart.usart, USART_IT_TC, ENABLE);
    return len;
}
int UsartFunc_Read(UsartFunc_t* usart_func, uint8_t* buf, uint16_t len) {
    if (usart_func == NULL || buf == NULL) {
        return -1;
    }
    // 获取当前写入位置
    uint16_t now_pos =
        usart_func->rx_dma_arg.dma_buf_size -
        DMA_GetCurrDataCounter(usart_func->rx_dma_arg.dma_stream);
    uint16_t read_len = 0;
    uint8_t* read_buf = (uint8_t*)usart_func->rx_dma_arg.dma_mem_addr;
    if (now_pos == usart_func->last_read_pos) {
        return 0;
    }
    // 当前写入位置大于上一次读取位置,说明没有环形直接读取
    if (now_pos > usart_func->last_read_pos) {
        read_len = now_pos - usart_func->last_read_pos > len
                       ? len
                       : now_pos - usart_func->last_read_pos;
        memcpy(buf, read_buf + usart_func->last_read_pos, read_len);

    } else {  // 当前写入位置小于上一次读取位置,说明有循环,分成两次读取,环形后半部分,环形前半部分
        // 后半部分读取
        uint16_t suffix_read_len =
            usart_func->rx_dma_arg.dma_buf_size - usart_func->last_read_pos >
                    len
                ? len
                : usart_func->rx_dma_arg.dma_buf_size -
                      usart_func->last_read_pos;
        memcpy(buf, read_buf + usart_func->last_read_pos, suffix_read_len);
        // 前半部分读取
        uint16_t prefix_read_len =
            now_pos > len - suffix_read_len ? len - suffix_read_len : now_pos;
        memcpy(buf + suffix_read_len, read_buf, prefix_read_len);
        read_len = suffix_read_len + prefix_read_len;
    }
    usart_func->last_read_pos += read_len;
    // 如果读取位置大于缓冲区大小,说明读取了环形部分,需要减去缓冲区大小
    if (usart_func->last_read_pos >= usart_func->rx_dma_arg.dma_buf_size) {
        usart_func->last_read_pos -= usart_func->rx_dma_arg.dma_buf_size;
    }
    return read_len;
}
