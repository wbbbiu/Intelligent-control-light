#ifndef __ESP8266_CONFIG_H__
#define __ESP8266_CONFIG_H__
#include "stm32f4xx.h"
#define ESP8266_USART USART2
#define ESP8266_BAUD 115200
#define ESP8266_RX_PORT GPIOA
#define ESP8266_RX_PIN GPIO_Pin_3
#define ESP8266_TX_PORT GPIOA
#define ESP8266_TX_PIN GPIO_Pin_2
#define ESP8266_RX_DMA_CHANNEL DMA_Channel_4
#define ESP8266_RX_DMA_STREAM DMA1_Stream5
#define ESP8266_TX_DMA_CHANNEL DMA_Channel_4
#define ESP8266_TX_DMA_STREAM DMA1_Stream6
#define ESP8266_TX_DMA_BUF_SIZE 1024
#define ESP8266_RX_DMA_BUF_SIZE 1500
#define ESP8266_PER_ADDR ((uint32_t)&USART2->DR)
enum ESP_Replay_Code {
    REPLAY_SUCCESS = 200,         // 回复设置成功
    REPLAY_ERROR = 400,           // 全属性不存在
    REPLAY_ERROR_HARDWARE = 500,  // 硬件执行失败
};
extern const char* ESP_Replay_Code_Msg[3];
#endif