#ifndef _ADC_BASE_H
#define _ADC_BASE_H
#include "stm32f4xx.h"
#include "base.h"
#define ADC_ERR_VLAUE 0XFFFF
typedef enum ADC_Trigger_Mode{
   TRIGGER_SOFT,
   TRIGGER_HARD

}ADC_Trigger_Mode;
typedef struct ADC_Info{
    ADC_TypeDef *adc;//使用那个ADC
    uint8_t channel;//ADC通道
    Gpio_Base base;//对应GPIO口
}ADC_Info;
typedef struct {
    char *name;//传感器名字
    uint32_t sample_interval_ms;//采样时间间隔
    ADC_Trigger_Mode trigger_mode;//触发模式
    uint8_t percentage;//百分比
    ADC_Info adc;
    uint32_t (*Read_func)(ADC_Info *adc);

    uint32_t raw_value;//当前读取到的值
    uint32_t last_sample_time;//上一次采样时间
    uint8_t polarity;//影响极性是正向还是负向正向是
    System_Error_t error;
    
    
}Sensor_Handle_t;
void adc_hard_init(ADC_Info *adc,TIM_TypeDef *TIM);
void adc_soft_init(ADC_Info *adc);
uint32_t adc_hard_read(ADC_Info *adc);
uint32_t adc_soft_read(ADC_Info *adc);
void ADC_Info_Create(ADC_Info *info,ADC_TypeDef *adc,uint8_t channel,GPIO_TypeDef *gpio_port,uint16_t gpio_pin);
void Sensor_Handle_Create(Sensor_Handle_t *sensor,ADC_Info *adc,char *name,uint32_t sample_interval_ms,ADC_Trigger_Mode Trigger_mode);
int Sensor_Read(Sensor_Handle_t *sensor);
#endif