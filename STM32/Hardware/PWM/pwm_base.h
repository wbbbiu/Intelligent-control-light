#ifndef PWM_BASE_H
#define PWM_BASE_H
#include "stm32f4xx.h"
#include "base.h"
#include "SelfError.h"
typedef struct {
     TIM_TypeDef *tim;//指定定时器
     uint16_t channel;//指定通道
     uint32_t frequency_pwm;//指定这个pwm频率
     uint32_t resolution;//指定分辨率
     uint8_t active_polarity;//有效极性
     uint32_t now_duty;
     System_Error_t error;//错误码
}PWM_Info;
//创建这个PWM
void PWM_Create(PWM_Info *pwm,TIM_TypeDef *tim,uint16_t channel,uint32_t frequency_pwm,uint32_t resoulution,uint8_t active_polarity);
//初始化这个PWM成功为正数,失败负数
int PWM_BaseInit(PWM_Info *info);
//设置占空比
void PWM_SetDuty(PWM_Info *info,uint16_t duty);
#endif