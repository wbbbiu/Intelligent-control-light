#ifndef __VOICE_H__
#define __VOICE_H__
#include "IoT_Protocol.h"
#include "IoT_Usart.h"
#include "Usart_Func.h"
#include "use.h"

#define VOICE_RX_PORT GPIOC
#define VOICE_RX_PIN GPIO_Pin_11
#define VOICE_TX_PORT GPIOC
#define VOICE_TX_PIN GPIO_Pin_10
#define VOICE_USART_NOW USART3
#define VOICE_RX_DMA_STREAM DMA1_Stream1
#define VOICE_RX_DMA_CHANNEL DMA_Channel_4
#define VOICE_RX_PER_ADDR ((uint32_t)&(USART3->DR))
#define VOICE_TX_PER_ADDR ((uint32_t)&(USART3->DR))
#define VOICE_TX_DMA_STREAM DMA1_Stream3
#define VOICE_TX_DMA_CHANNEL DMA_Channel_4
#define VOICE_BAUD 115200
#define VOICE_DMA_BUF_SIZE 1024

extern uint8_t voice_dma_buf[VOICE_DMA_BUF_SIZE];
// 这个语音发给stm32的指令
typedef enum Voice_To_STM32 {
    VOICE_LAMP_ON = 0x01,  // 开灯
    VOICE_LAMP_OFF,        // 关灯
    VOICE_LAMP_BRIGHT,     // 亮一点
    VOICE_LAMP_DARK,       // 暗一点
    VOICE_LAMP_COLOR,      // 设置颜色
    VOICE_QUERY_WEATHER,   // 查询天气 (0x06)
    VOICE_QUERY_DATE       // 查询今天特殊日子 (0x07)
} Voice_To_STM32;

enum WIFI_STATUS {
    // wifi连接状态
    WIFI_CONNECTED = 0,
    // wifi连接成功
    WIFI_CONNECTED_SUCCESS = 1,
    // wifi连接成功并已经播报
    WIFI_CONNECTED_BROADCAST = 3,
    // wifi连接失败
    WIFI_CONNECTED_FAILED = 2,
};

// 这个语音接收来自32的命令
typedef enum Voice_From_STM32 {
    VOICE_TTS = 0x01,  // 文本转语音命令
    VOICE_VOLUME,      // 音量命令
} Voice_From_STM32;
void Voice_Frame_Handler(IoT_Protocol_Frame_t* frame);
void Voice_Idle_Handler(void* context);
extern IoT_Usart_t voice_usart;
void Voice_Init(void);
// 设置音量
void Voice_Volume_Set(uint8_t volume);
// 文本转语音
void Voice_TTS(char* text);

#endif