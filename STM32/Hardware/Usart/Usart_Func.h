#ifndef USART_FUNCTION_H_
#define USART_FUNCTION_H_
#include "stm32f4xx.h"
#include "Usart_Base.h"
#include <stdint.h>
typedef struct Dma_Arg{
    uint32_t channel;//DMA通道号
    DMA_Stream_TypeDef * dma_stream;//DMA流号
    uint32_t dma_periph_addr;//外设地址
    uint32_t dma_mem_addr;//内存地址
    uint32_t dma_buf_size;//DMA缓冲区大小
    uint32_t dma_priority;//DMA优先级
}Dma_Arg;
/*
 * @brief 串口功能配置参数
 * @param usart 串口设备指针
 * @param rx_dma_arg 接收DMA参数
 * @param tx_dma_arg 发送DMA参数
 * @param DMA_TX_Clear_Flag DMA每次发送前要清楚的上一次发送的标志,查询手册自己使用的DMA通道,至少包含DMA_TCIF位
 */
typedef struct UsartFunc_Config{
    UsartDevice_Config usart_config;
    Dma_Arg rx_dma_arg;
    Dma_Arg tx_dma_arg;
}UsartFunc_Config;

typedef struct UsartFunc_t{
    Usart_Device usart;
    void (*idle_cb)(void* arg);
    void* arg;
    Dma_Arg rx_dma_arg;
    Dma_Arg tx_dma_arg;
    volatile uint8_t tc_done;//上一次发送完成标志位
    volatile uint16_t last_read_pos;//上一次读取的位置
} UsartFunc_t;
/**
 * @brief 创建串口功能实例
 * @param config  配置参数
 * @param idle_cb 空闲线回调（可为 NULL）
 * @param context 回调上下文参数
 * @return 实例指针，失败返回 NULL
 * @note 该函数会初始化串口DMA接收和发送
 */
UsartFunc_t * UsartFunc_Init(UsartFunc_t *usart_func,void (*idle_cb)(void* arg),void* arg,UsartFunc_Config *config);
/**
 * @brief 写入数据到串口
 * @param usart_func 串口功能实例指针
 * @param data 数据指针
 * @param len 数据长度
 * @return 写入数据长度，失败返回负数
 * @note 该函数会阻塞等待发送完成
 */
int UsartFunc_Send(UsartFunc_t *usart_func,uint8_t* data,uint16_t len);
/**
 * @brief 从串口读取数据
 * @param usart_func 串口功能实例指针
 * @param buf 数据指针
 * @param len 读取数据长度
 * @return 读取数据长度，失败返回负数
 * @note 该函数会阻塞等待接收完成
 */
int UsartFunc_Read(UsartFunc_t *usart_func,uint8_t *buf,uint16_t len);
#endif
