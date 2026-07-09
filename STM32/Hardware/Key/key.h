#ifndef KEY_H
#define KEY_H
#include "Exti.h"
#include "base.h"
#include "stm32f4xx.h"

#define KEY_SHAKE_TIME 20
#define KEY_LONG_PRESS_TIME 3000  // 长按判定阈值 (ms)
#define KEY_MAX 2

typedef enum {
    KEY_STATE_IDLE = 0,
    KEY_STATE_DEBOUNCE,
    KEY_STATE_PRESSED,
    KEY_STATE_WAIT_RELEASE
} KeyState_t;
typedef enum {
    KEY_RELEASE = 0,
    KEY_SHORT_PRESS = 1,
    KEY_LONG_PRESS = 2,
} KeyPress_t;
typedef struct Key {
    Gpio_Base gpio;
    uint32_t press_time;
    uint8_t key_id;
    uint8_t state;
    uint8_t press_type;
} Key;
extern Key keys[KEY_MAX];
/**
 * @brief 创建一个按键实例
 * @param gpio 按键引脚配置
 * @return uint8_t 按键实例ID
 */
uint8_t Key_Create( Gpio_Base* gpio);
void Key_Loop();
void Key_LongPress_Register(uint8_t key_id, void (*callback)(void* arg),
                            void* arg);
void Key_ShortPress_Register(uint8_t key_id, void (*callback)(void* arg),
                             void* arg);
#endif