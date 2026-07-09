#include "key.h"

#include "Exti.h"
#include "base.h"
#include "use.h"

// ==========================================
// 全局状态掩码 (Bitmasks)
// ==========================================
volatile uint32_t g_key_wait_mask = 0;   // 正在状态机中轮询的按键掩码
volatile uint32_t g_key_short_mask = 0;  // 触发短按的按键掩码
volatile uint32_t g_key_long_mask = 0;   // 触发长按的按键掩码

// ==========================================
// 按键实例与回调函数池
// ==========================================
Key g_keys[KEY_MAX] = {0};
static uint8_t g_key_id = 0;
// 短按回调池 (内部私有)
static void (*g_key_short_callbacks[KEY_MAX])(void* arg) = {NULL};
static void* g_key_short_args[KEY_MAX] = {NULL};

// 长按回调池 (内部私有)
static void (*g_key_long_callbacks[KEY_MAX])(void* arg) = {NULL};
static void* g_key_long_args[KEY_MAX] = {NULL};

// 内部函数声明
static void Key_Update_StateMachine(uint8_t key_id);

// ==========================================
// 接口函数实现
// ==========================================

// 注册短按回调函数
void Key_ShortPress_Register(uint8_t key_id, void (*callback)(void* arg),
                             void* arg) {
    if (key_id < KEY_MAX) {
        g_key_short_callbacks[key_id] = callback;
        g_key_short_args[key_id] = arg;
    }
}

// 注册长按回调函数
void Key_LongPress_Register(uint8_t key_id, void (*callback)(void* arg),
                            void* arg) {
    if (key_id < KEY_MAX) {
        g_key_long_callbacks[key_id] = callback;
        g_key_long_args[key_id] = arg;
    }
}

// 外部中断回调 (按键按下瞬间触发)
void Key_EXTI_Callback(void* arg) {
    // print_str(0, 4, "KEY_EXTI_Callback");
    Key* key = (Key*)arg;
    key->press_time = get_sys_tick();
    key->state = KEY_STATE_DEBOUNCE;
    g_key_wait_mask |= (1 << key->key_id);  // 唤醒状态机
    EXTI_Close(&key->gpio);                 // 关闭中断，防止重复触发
}

// 按键硬件初始化
uint8_t Key_Create(Gpio_Base* gpio) {
    uint8_t key_id = g_key_id;

    if (key_id >= KEY_MAX) {
        return 0xFF;
    }
    g_keys[key_id].gpio = *gpio;
    g_keys[key_id].press_time = 0;
    g_keys[key_id].state = KEY_STATE_IDLE;
    g_keys[key_id].key_id = key_id;
    g_key_id++;
    GPIO_In_Init(&g_keys[key_id].gpio, GPIO_IN_HIGH);
    Exti_Init(&g_keys[key_id].gpio, EXTI_Trigger_Falling, Key_EXTI_Callback,
              &g_keys[key_id]);
    return key_id;
}

// 按键主循环调度器
void Key_Loop(void) {
    // 1. 分发短按事件
    if (g_key_short_mask) {
        for (int i = 0; i < KEY_MAX; i++) {
            if ((g_key_short_mask & (1 << i)) != 0) {
                if (g_key_short_callbacks[i]) {
                    g_key_short_callbacks[i](g_key_short_args[i]);
                }
                g_key_short_mask &= ~(1 << i);
            }
        }
    }

    // 2. 分发长按事件
    if (g_key_long_mask) {
        for (int i = 0; i < KEY_MAX; i++) {
            if ((g_key_long_mask & (1 << i)) != 0) {
                if (g_key_long_callbacks[i]) {
                    g_key_long_callbacks[i](g_key_long_args[i]);
                }
                g_key_long_mask &= ~(1 << i);
            }
        }
    }

    // 3. 驱动按键状态机运转
    if (g_key_wait_mask) {
        for (int i = 0; i < KEY_MAX; i++) {
            if ((g_key_wait_mask & (1 << i)) != 0) {
                Key_Update_StateMachine(i);
            }
        }
    }
}

// ==========================================
// 内部状态机核心逻辑
// ==========================================
static void Key_Update_StateMachine(uint8_t key_id) {
    uint32_t current_tick = get_sys_tick();

    // 硬件抽象：将引脚电平转化为纯粹的逻辑真假 (0为按下，1为松开)
    uint8_t is_pressed = (GPIO_ReadInputDataBit(g_keys[key_id].gpio.port,
                                                g_keys[key_id].gpio.pin) == 0);
    switch (g_keys[key_id].state) {
        case KEY_STATE_IDLE:
            break;

        case KEY_STATE_DEBOUNCE:
            if (current_tick - g_keys[key_id].press_time > KEY_SHAKE_TIME) {
                if (is_pressed) {
                    g_keys[key_id].state = KEY_STATE_PRESSED;
                    g_keys[key_id].press_time = current_tick;
                } else {
                    g_keys[key_id].state = KEY_STATE_IDLE;
                    g_key_wait_mask &= ~(1 << key_id);
                    EXTI_Open(
                        &g_keys[key_id].gpio);  // 打开中断，等待下一次按下
                }
            }
            break;

        case KEY_STATE_PRESSED:
            if (!is_pressed) {
                // 提前松手 -> 触发短按
                g_keys[key_id].press_type = KEY_SHORT_PRESS;

                // 不直接回 IDLE，而是进入松手消抖阶段
                g_keys[key_id].state = KEY_STATE_WAIT_RELEASE;
                g_keys[key_id].press_time =
                    current_tick;  // 重置时间戳，用于松开计时
            } else if (current_tick - g_keys[key_id].press_time >
                       KEY_LONG_PRESS_TIME) {
                // 一直按着且超时 -> 触发长按
                g_keys[key_id].press_type = KEY_LONG_PRESS;

                g_keys[key_id].state = KEY_STATE_WAIT_RELEASE;
                g_keys[key_id].press_time =
                    current_tick;  // 重置时间戳，用于松开计时
            }
            break;

        case KEY_STATE_WAIT_RELEASE:
            if (is_pressed) {
                // 如果在松开期间又读到了按下（说明是金属弹片在抖动）
                // 刷新计时起点，重新开始算松手时间
                g_keys[key_id].press_time = current_tick;
            } else if (current_tick - g_keys[key_id].press_time >
                       KEY_SHAKE_TIME) {
                // 连续 15ms (KEY_SHAKE_TIME) 都是稳定的高电平，确认真正松手！
                g_keys[key_id].state = KEY_STATE_IDLE;
                if (g_keys[key_id].press_type == KEY_SHORT_PRESS) {
                    g_key_short_mask |= (1 << key_id);
                } else if (g_keys[key_id].press_type == KEY_LONG_PRESS) {
                    g_key_long_mask |= (1 << key_id);
                }
                g_key_wait_mask &= ~(1 << key_id);  // 彻底结束本次按键生命周期
                EXTI_Open(&g_keys[key_id].gpio);    // 打开中断，等待下一次按下
            }
            break;
    }
}