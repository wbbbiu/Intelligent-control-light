#ifndef WS2812_BASE_H
#define WS2812_BASE_H
#define WS2812_CODE_0 50
#define WS2812_CODE_1 132
#define WS2812_CODE_RESET 0
#include "WS2812_Config.h"
#include "base_pwm.h"

extern uint16_t grb_dutys[GRB_BUF_SIZE];
extern uint8_t grbs[32][3];
typedef struct WS2812_Device_t WS2812_Device_t;
struct WS2812_Device_t {
    uint8_t color;               // 颜色
    uint8_t brightness;          // 亮度
    uint16_t time_shutdowm_sec;  // 定时关闭时间
    void* hw_context;
};
void WS2812_Pwm_Init(Base_Pwm_t* pwm, TIM_TypeDef* tim, uint16_t channel);
System_Error_t WS2812_DMA_Init(uint16_t buf_size, uint32_t m_addr);
void WS2812_Start(void);
void WS2812_Stop();
#endif