#ifndef WS2812_CORE_H
#define WS2812_CORE_H
#include "WS2812_Config.h"
#include "WS2812_Function.h"

void Lamp_Init(void);
void Lamp_Start(void);
void Lamp_Stop(void);
void Lamp_SetColor(uint32_t color);
void Lamp_SetBrightness(uint8_t brightness);
void Lamp_Dark();
void Lamp_Bright();
void Lamp_SetColor_Off(uint8_t color_code);
#endif