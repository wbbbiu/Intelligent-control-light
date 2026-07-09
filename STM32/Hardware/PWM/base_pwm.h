#ifndef BASE_PWM_H
#define BASE_PWM_H
#include "base.h"
typedef struct Base_Pwm_t {
    TIM_TypeDef* tim;         // 触发的定时器
    uint16_t channel;         // 触发的通道
    uint32_t frequency;       // pwm的频率
    uint32_t resolution;      // pwm的分辨率
    uint8_t active_polarity;  // 输出极性
    uint32_t now_duty;        // 现在的占空比
} Base_Pwm_t;
// 创建一个pwm
// @param pwm pwm的指针
// @param tim 触发的定时器
// @param channel 触发的通道
// @param frequency pwm的频率
// @param resolution pwm的分辨率
// @param polarity 输出极性
// @return void
void Base_Pwm_Create(Base_Pwm_t* pwm, TIM_TypeDef* tim, uint16_t channel,
                     uint32_t frequency, uint32_t resolution, uint8_t polarity);
System_Error_t Base_Pwm_Init(Base_Pwm_t* pwm);
void Base_Pwm_SetDuty(Base_Pwm_t* pwm, uint32_t val);
void Base_Pwm_Stop(Base_Pwm_t* pwm);
void Base_Pwm_Start(Base_Pwm_t* pwm);
#endif