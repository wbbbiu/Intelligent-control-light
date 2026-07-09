#ifndef ADC_PWM_MODULE_H
#define ADC_PWM_MODULE_H
#include "adc_base.h"
#include "pwm_base.h"
typedef enum{
      SAMPLE_STATE,
      TRIGGER_STATE,
      ERROR_STATE
}Enviroment_Controller_State;
typedef struct {
   Sensor_Handle_t *sensors;
   uint8_t sensor_count;
   uint8_t proportion_base;//百分比基数
   uint32_t sample_interval_ms;
   uint32_t last_sample_time;

   PWM_Info *pwm;
   uint32_t current_duty;
   uint16_t state;
   System_Error_t error;
}Enviroment_Controller_t;
//初始化函数
void Enivroment_Controller_Create(Enviroment_Controller_t *enivroment_controller,Sensor_Handle_t *sensors,uint8_t sensor_count,PWM_Info *pwm,uint32_t sample_interval_ms);
//一个计算这个占空比的函数
int Controller_Calculate_Duty(Enviroment_Controller_t *enviroment_controller);

#endif