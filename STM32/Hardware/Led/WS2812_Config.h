#ifndef WS2812_CONTEXT_H
#define WS2812_CONTEXT_H
#include "stm32f4xx.h"
// ----------------------------配置WS2812的参数-----------------------------
// 配置WS2812的引脚和这个定时器的参数,以及DMA的参数,以及定时器的参数
#define LED_PORT GPIOC      // LED引脚端口
#define LED_PIN GPIO_Pin_8  // LED引脚号
#define LED_TIM TIM8        // LED定时器号
#define WS2812_DMA_STREAM DMA2_Stream4
#define WS2812_DMA_CHANNEL DMA_Channel_7
#define WS2812_PER_ADDR ((uint32_t)&TIM8->CCR3)

// ----------------------------小灯数量-----------------------------
#define WS2812_COUNT 24  // 灯的数量

// ----------------------------DMA缓冲区大小-----------------------------
// 这个DMA缓冲区大小,一个灯24个字节,一次DMA能传输20个灯,在启用半传输中断,每次10个灯之后就触发一次新数据写入
#define GRB_BUF_SIZE 480
// DMA缓冲区大小除每个灯24个字节,再除2,就是每次半传输的数量
#define LEDS_PER_HALF (GRB_BUF_SIZE / 24 / 2)

// ----------------------------总灯数量-----------------------------
// 总灯数量,包括填充的灯,并且这个地方你填充完并不代表输出完,因此还需要再多加一组灯
#define TOTAL_PADDED_LEDS ((WS2812_COUNT + 10 + 9) / 10 * 10 + 10)

typedef enum {
    COLOR_NATURAL_WHITE = 0,  // 自然白    H=0,   S=0
    COLOR_WARM_WHITE,         // 暖白      H=30,  S=20
    COLOR_WARM_YELLOW,        // 暖黄      H=45,  S=70
    COLOR_CORAL_ORANGE,       // 珊瑚橙    H=16,  S=85
    COLOR_ROSE_RED,           // 玫瑰红    H=345, S=80
    COLOR_LAVENDER,           // 薰衣草紫  H=270, S=45
    COLOR_SAKURA_PINK,        // 樱花粉    H=340, S=40
    COLOR_SKY_BLUE,           // 天空蓝    H=210, S=60
    COLOR_MINT_CYAN,          // 薄荷青    H=168, S=55
    COLOR_GALAXY_BLUE,        // 星空紫蓝  H=240, S=65
    COLOR_COUNT
} Bedroom_Color_t;
typedef struct {
    uint16_t h;  // 0~360
    uint8_t s;   // 0~100
} HS_Value_t;
extern const HS_Value_t bedroom_color_table[COLOR_COUNT];
#endif