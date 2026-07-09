#include "WS2812_Core.h"
WS2812_Device_t ws2812 = {0};
Base_Pwm_t led_pwm = {0};
void Lamp_Init(void) {
    Gpio_Base gpio = {.pin = LED_PIN, .port = LED_PORT};
    GPIO_AFOut_Init(&gpio, GPIO_AF_TIM8);
    ws2812.brightness = 100;
    ws2812.color = COLOR_NATURAL_WHITE;

    WS2812_Pwm_Init(&led_pwm, TIM8, TIM_Channel_3);
    WS2812_DMA_Init(GRB_BUF_SIZE, (uint32_t)grb_dutys);
    WS2812_TurnOff(&ws2812);
}
void Lamp_Stop(void) { WS2812_TurnOff(&ws2812); }
void Lamp_SetColor(uint32_t color) { WS2812_SetColor(&ws2812, color); }
void Lamp_SetBrightness(uint8_t brightness) {
    WS2812_SetBrightness(&ws2812, brightness);
}
void Lamp_Start(void) { WS2812_TurnOn(&ws2812); }
void Lamp_Dark() {
    if (ws2812.brightness < 20) {
        ws2812.brightness = 20;
    }
    WS2812_SetBrightness(&ws2812, ws2812.brightness - 20);
}
void Lamp_Bright() {
    if (ws2812.brightness > 80) {
        ws2812.brightness = 80;
    }
    WS2812_SetBrightness(&ws2812, ws2812.brightness + 20);
}
void Lamp_SetColor_Off(uint8_t color_code) {
    WS2812_SetColor_Off(&ws2812, color_code);
}
