#include "adc_base.h"

static uint32_t ADC_clocks[3] = {RCC_APB2Periph_ADC1, RCC_APB2Periph_ADC2,
                                 RCC_APB2Periph_ADC3};
static inline void ADC_clock_Init(ADC_TypeDef* adc) {
    uint32_t adc_index = ((uint32_t)adc - (uint32_t)ADC1) / 0X100;
    RCC_APB2PeriphClockCmd(ADC_clocks[adc_index], ENABLE);
}
void adc_hard_init(ADC_Info* adc, TIM_TypeDef* TIM) {}
void adc_soft_init(ADC_Info* adc) {
    // 设置这个时钟
    GPIO_Clock_Init(adc->base.port);
    ADC_clock_Init(adc->adc);
    // 配置GPIO
    GPIO_InitTypeDef GINIT;
    GINIT.GPIO_Mode = GPIO_Mode_AN;  // 模拟模式
    GINIT.GPIO_Pin = adc->base.pin;
    GINIT.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(adc->base.port, &GINIT);

    ADC_InitTypeDef INIT;
    ADC_StructInit(&INIT);
    INIT.ADC_ExternalTrigConvEdge =
        ADC_ExternalTrigInjecConvEdge_None;    // 软中断触发
    INIT.ADC_ContinuousConvMode = DISABLE;     // 关闭连续
    INIT.ADC_DataAlign = ADC_DataAlign_Right;  // 右对齐,左对齐会大16倍
    INIT.ADC_ScanConvMode = DISABLE;           // 关闭扫描
    INIT.ADC_Resolution = ADC_Resolution_12b;  // 设置精度也就是我们的刻度
    INIT.ADC_NbrOfConversion = 1;              // 设置通道数目
    ADC_Init(adc->adc, &INIT);
    // 设置规则通道以及这个,采样顺序1就是采样顺序
    ADC_RegularChannelConfig(adc->adc, adc->channel, 1,
                             ADC_SampleTime_56Cycles);
    ADC_Cmd(adc->adc, ENABLE);
}
uint32_t adc_hard_read(ADC_Info* adc) { return 1; }
uint32_t adc_soft_read(ADC_Info* adc) {
    ADC_RegularChannelConfig(adc->adc, adc->channel, 1,
                             ADC_SampleTime_56Cycles);
    ADC_SoftwareStartConv(adc->adc);
    uint16_t timeout = 10000;
    while (ADC_GetFlagStatus(adc->adc, ADC_FLAG_EOC) == RESET) {
        timeout--;
        if (timeout <= 0) {
            return ADC_ERR_VLAUE;
        }
    }
    ADC_ClearFlag(adc->adc, ADC_FLAG_EOC);
    return ADC_GetConversionValue(adc->adc);
}
void ADC_Info_Create(ADC_Info* info, ADC_TypeDef* adc, uint8_t channel,
                     GPIO_TypeDef* gpio_port, uint16_t gpio_pin) {
    info->adc = adc;
    info->base.port = gpio_port;
    info->base.pin = gpio_pin;
    info->channel = channel;
}
void Sensor_Handle_Create(Sensor_Handle_t* sensor, ADC_Info* adc, char* name,
                          uint32_t sample_interval_ms,
                          ADC_Trigger_Mode Trigger_mode) {
    sensor->adc = *adc;
    sensor->name = name;
    sensor->sample_interval_ms = sample_interval_ms;
    sensor->trigger_mode = Trigger_mode;
    if (sensor->trigger_mode == TRIGGER_SOFT) {
        sensor->Read_func = adc_soft_read;
        adc_soft_init(&sensor->adc);
    } else {
        sensor->Read_func = adc_hard_read;
        adc_hard_init(&sensor->adc, TIM1);
    }
}
int Sensor_Read(Sensor_Handle_t* sensor) {
    if (get_sys_tick() - sensor->last_sample_time >=
        sensor->sample_interval_ms) {
        if (sensor->trigger_mode == TRIGGER_SOFT)
            sensor->raw_value = adc_soft_read(&sensor->adc);
        else
            sensor->raw_value = adc_hard_read(&sensor->adc);
        if (sensor->raw_value == ADC_ERR_VLAUE) {
            sensor->error.bits.module = MOD_ADC;
            sensor->error.bits.errno = ADC_TIME_OUT;
        }
        sensor->last_sample_time = get_sys_tick();
        return 1;
    }
    return 0;
}