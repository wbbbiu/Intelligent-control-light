#ifndef WS2812_FUNCTION_H
#define WS2812_FUNCTION_H

#include "WS2812_Base.h"
#include "WS2812_Config.h"
// 灯状态
#define LAMP_OFF 0
#define LAMP_ON 1
void WS2812_SetColor(WS2812_Device_t* WS2812, uint8_t color_code);
void WS2812_SetBrightness(WS2812_Device_t* WS2812, uint8_t brightness);
void WS2812_SetHSV(WS2812_Device_t* WS2812, uint16_t h, uint8_t s, uint8_t v);
void WS2812_SetColor_Off(WS2812_Device_t* WS2812, uint8_t color_code);

void WS2812_TurnOn(WS2812_Device_t* WS2812);
void WS2812_TurnOff(WS2812_Device_t* WS2812);
void WS2812_Init(WS2812_Device_t* WS2812);
extern volatile uint8_t lamp_state;
#endif