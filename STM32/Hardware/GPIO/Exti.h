#ifndef _EXIT_H
#define _EXIT_H
#include "base.h"
#include "stm32f4xx.h"
#include "use.h"

typedef struct Exit {
    Gpio_Base gpio;
} Exit;
void Exti_Init(Gpio_Base* gpio, uint8_t exti_trigger, void (*callback)(void*),
               void* arg);
static inline void EXTI_Close(Gpio_Base* gpio) { EXTI->IMR &= ~(gpio->pin); }
static inline void EXTI_Open(Gpio_Base* gpio) { EXTI->IMR |= (gpio->pin); }
#endif