#include "WS2812_Base.h"

#include "Events.h"
#include "WS2812_Config.h"
#include "base_pwm.h"
#include "use.h"

uint8_t grbs[32][3] = {
    {150, 145, 130}, {50, 255, 150}, {0, 0, 255}, {255, 0, 0}, {0, 255, 0}};
uint16_t grb_dutys[GRB_BUF_SIZE] = {0};

void WS2812_Pwm_Init(Base_Pwm_t* pwm, TIM_TypeDef* tim, uint16_t channel) {
    Base_Pwm_Create(pwm, tim, channel, 800000, 210, 1);
    Base_Pwm_Init(pwm);
}
System_Error_t WS2812_DMA_Init(uint16_t buf_size, uint32_t m_addr) {
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
    DMA_InitTypeDef INIT;
    System_Error_t err = {.all = 0};
    DMA_StructInit(&INIT);
    INIT.DMA_BufferSize = buf_size;
    INIT.DMA_Channel = WS2812_DMA_CHANNEL;
    INIT.DMA_DIR = DMA_DIR_MemoryToPeripheral;
    INIT.DMA_Memory0BaseAddr = m_addr;
    INIT.DMA_MemoryDataSize =
        DMA_MemoryDataSize_HalfWord;  // 搬运到这个pwm占空比,占空比就是16位
    INIT.DMA_MemoryInc = DMA_MemoryInc_Enable;
    INIT.DMA_Mode = DMA_Mode_Circular;
    INIT.DMA_PeripheralBaseAddr = WS2812_PER_ADDR;
    INIT.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    INIT.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    INIT.DMA_Priority = DMA_Priority_VeryHigh;
    DMA_Init(WS2812_DMA_STREAM, &INIT);
    TIM_DMACmd(TIM8, TIM_DMA_CC3, ENABLE);
    DMA_ITConfig(WS2812_DMA_STREAM, DMA_IT_HT, ENABLE);
    DMA_ITConfig(WS2812_DMA_STREAM, DMA_IT_TC, ENABLE);
    NVIC_Configuration(DMA2_Stream4_IRQn, 0, 0);
    return err;
}

void WS2812_Start() {
    WS2812_Stop();
    TIM_ClearFlag(TIM8, TIM_FLAG_Update | TIM_FLAG_CC3);
    DMA_SetCurrDataCounter(WS2812_DMA_STREAM, GRB_BUF_SIZE);
    DMA_Cmd(WS2812_DMA_STREAM, ENABLE);
    TIM_Cmd(TIM8, ENABLE);
}
void WS2812_Stop() {
    // delay_us(100);
    DMA_Cmd(WS2812_DMA_STREAM, DISABLE);
    while (DMA_GetCmdStatus(WS2812_DMA_STREAM) != DISABLE);
    DMA_ClearFlag(WS2812_DMA_STREAM,
                  DMA_FLAG_TCIF4 | DMA_FLAG_HTIF4 | DMA_FLAG_TEIF4);
    TIM_SetCompare3(TIM8, 0);
    TIM_SetCounter(TIM8, 0);
    TIM_GenerateEvent(TIM8, TIM_EventSource_Update);
    TIM_Cmd(TIM8, DISABLE);
}
