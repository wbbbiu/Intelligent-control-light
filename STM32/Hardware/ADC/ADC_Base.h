#ifndef __ADC_BASE_H__
#define __ADC_BASE_H__
#include "stm32f4xx.h"
typedef struct ADC_Config {
    ADC_TypeDef* adc;
    uint32_t adc_channel;
} ADC_Base;
#endif