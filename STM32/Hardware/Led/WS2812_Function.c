#include "WS2812_Function.h"

#include <math.h>

#include "use.h"
volatile uint8_t lamp_state = LAMP_OFF;
static volatile uint32_t g_cached_grb = 0;
static volatile uint32_t g_cached_index = 0;
uint32_t HSV_to_GRB(uint16_t h, uint8_t s, uint8_t v) {
    float H = h % 360;
    float S = s / 100.0f;
    float V = v / 100.0f;
    float C = V * S;
    float X = C * (1.0f - fabs(fmod(H / 60.0f, 2.0f) - 1.0f));
    float m = V - C;
    float r1 = 0, g1 = 0, b1 = 0;
    if (H >= 0 && H < 60) {
        r1 = C;
        g1 = X;
        b1 = 0;
    } else if (H >= 60 && H < 120) {
        r1 = X;
        g1 = C;
        b1 = 0;
    } else if (H >= 120 && H < 180) {
        r1 = 0;
        g1 = C;
        b1 = X;
    } else if (H >= 180 && H < 240) {
        r1 = 0;
        g1 = X;
        b1 = C;
    } else if (H >= 240 && H < 300) {
        r1 = X;
        g1 = 0;
        b1 = C;
    } else {
        r1 = C;
        g1 = 0;
        b1 = X;
    }
    // 算出真实的 0-255 RGB 像素值
    uint8_t R = (uint8_t)((r1 + m) * 255.0f);
    uint8_t G = (uint8_t)((g1 + m) * 255.0f);
    uint8_t B = (uint8_t)((b1 + m) * 255.0f);
    // 💡 硬件适配：打包成我们 DMA 需要的 GRB 格式！
    return ((uint32_t)G << 16) | ((uint32_t)R << 8) | (uint32_t)B;
}
static inline uint32_t Calculate_grb(WS2812_Device_t* ws2812) {
    uint8_t g = (uint16_t)grbs[ws2812->color][0] * ws2812->brightness / 100;
    uint8_t r = (uint16_t)grbs[ws2812->color][1] * ws2812->brightness / 100;
    uint8_t b = (uint16_t)grbs[ws2812->color][2] * ws2812->brightness / 100;
    uint32_t val = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;
    return val;
}
static void fill_half(uint16_t* buf) {
    uint16_t index = 0;
    for (int i = LEDS_PER_HALF; i >= 1; i--) {
        if (g_cached_index > TOTAL_PADDED_LEDS) {
            WS2812_Stop();
            g_cached_index = 0;
            break;
        } else if (g_cached_index >= WS2812_COUNT) {
            for (int j = 0; j < 24; j++) buf[index++] = WS2812_CODE_RESET;
            g_cached_index += i;
            break;
        } else {
            for (int j = 23; j >= 0; j--) {
                if (g_cached_grb & (1 << j)) {
                    buf[index++] = WS2812_CODE_1;
                } else {
                    buf[index++] = WS2812_CODE_0;
                }
            }
        }
        g_cached_index++;
    }
}
void WS2812_Init(WS2812_Device_t* WS2812) { WS2812_SetHSV(WS2812, 0, 0, 0); }
void WS2812_TurnOn(WS2812_Device_t* WS2812) {
    WS2812_SetColor(WS2812, WS2812->color);
}
void WS2812_TurnOff(WS2812_Device_t* WS2812) { WS2812_SetHSV(WS2812, 0, 0, 0); }
void WS2812_SetColor_Off(WS2812_Device_t* WS2812, uint8_t color_code) {
    WS2812->color = color_code;
}
void WS2812_SetColor(WS2812_Device_t* WS2812, uint8_t color_code) {
    WS2812->color = color_code;
    HS_Value_t hs = bedroom_color_table[color_code];
    WS2812_SetHSV(WS2812, hs.h, hs.s, WS2812->brightness);
    if (WS2812->brightness > 0) {
        lamp_state = LAMP_ON;
    } else {
        lamp_state = LAMP_OFF;
    }
}
void WS2812_SetBrightness(WS2812_Device_t* WS2812, uint8_t brightness) {
    WS2812_Stop();
    if (brightness > 100) {
        brightness = 100;
    }
    WS2812->brightness = brightness;
    if (WS2812->brightness > 0) {
        lamp_state = LAMP_ON;
    } else {
        lamp_state = LAMP_OFF;
    }
    HS_Value_t hs = bedroom_color_table[WS2812->color];
    WS2812_SetHSV(WS2812, hs.h, hs.s, WS2812->brightness);
}
void WS2812_SetHSV(WS2812_Device_t* WS2812, uint16_t h, uint8_t s, uint8_t v) {
    WS2812_Stop();
    g_cached_index = 0;
    // 💡 绝杀：跳过数组，直接用算法生成纯正的颜色，存入缓存！
    uint32_t raw_grb = HSV_to_GRB(h, s, v);

    // 2. 剥离出原始的 G, R, B 分量
    float raw_G = (uint8_t)(raw_grb >> 16);
    float raw_R = (uint8_t)(raw_grb >> 8);
    float raw_B = (uint8_t)raw_grb;

    // 3. 💡【核心绝杀】：执行人眼伽马 2.2 曲线压缩！
    // 原理：将 0-255 的值归一化，做 2.2 次方幂运算，再放回 0-255。
    // 这能让低亮度下的数值呈现平滑下凹曲线，完美贴合人眼感光，彻底消灭发白！
    uint8_t comp_G = (uint8_t)(powf(raw_G / 255.0f, 2.2f) * 255.0f);
    uint8_t comp_R = (uint8_t)(powf(raw_R / 255.0f, 2.2f) * 255.0f);
    uint8_t comp_B = (uint8_t)(powf(raw_B / 255.0f, 2.2f) * 255.0f);

    // 4. 把压缩后的完美弹药打进全局缓存
    g_cached_grb = ((uint32_t)comp_G << 16) | ((uint32_t)comp_R << 8) | comp_B;

    fill_half(grb_dutys);
    fill_half(&grb_dutys[GRB_BUF_SIZE / 2]);
    WS2812_Start();
}
void DMA2_Stream4_IRQHandler(void) {
    if (DMA_GetITStatus(WS2812_DMA_STREAM, DMA_IT_HTIF4) != RESET) {
        fill_half(grb_dutys);
        DMA_ClearITPendingBit(WS2812_DMA_STREAM, DMA_IT_HTIF4);
    }

    if (DMA_GetITStatus(WS2812_DMA_STREAM, DMA_IT_TCIF4) != RESET) {
        fill_half(&grb_dutys[GRB_BUF_SIZE / 2]);
        DMA_ClearITPendingBit(WS2812_DMA_STREAM, DMA_IT_TCIF4);
    }
}
