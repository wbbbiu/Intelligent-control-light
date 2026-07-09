#include "Exti.h"
void (*EXTI_Callback[16])(void* arg);
void* EXTI_Callback_Arg[16];
typedef struct Gpio_Sou_Port {
    GPIO_TypeDef* port;
    uint8_t source_port;
} Gpio_Sou_Port;
const Gpio_Sou_Port port_map[9] = {
    {GPIOA, EXTI_PortSourceGPIOA}, {GPIOB, EXTI_PortSourceGPIOB},
    {GPIOC, EXTI_PortSourceGPIOC}, {GPIOD, EXTI_PortSourceGPIOD},
    {GPIOE, EXTI_PortSourceGPIOE}, {GPIOF, EXTI_PortSourceGPIOF},
    {GPIOG, EXTI_PortSourceGPIOG}, {GPIOH, EXTI_PortSourceGPIOH},
    {GPIOI, EXTI_PortSourceGPIOI}};
uint16_t Gpio_Get_Source_Pin(Gpio_Base* gpio) {
    return __builtin_ctz(gpio->pin);
}
uint16_t Gpio_Get_Interrupt(Gpio_Base* gpio) {
    switch (Gpio_Get_Source_Pin(gpio)) {
        case 0:
            return EXTI0_IRQn;

        case 1:
            return EXTI1_IRQn;
        case 2:
            return EXTI2_IRQn;
        case 3:
            return EXTI3_IRQn;
        case 4:
            return EXTI4_IRQn;
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            return EXTI9_5_IRQn;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            return EXTI15_10_IRQn;
        default:
            return 0;
            break;
    }
}
static inline uint8_t Gpio_Get_Source_Port(Gpio_Base* gpio) {
    for (int i = 0; i < 9; i++) {
        if (port_map[i].port == gpio->port) {
            return port_map[i].source_port;
        }
    }
    return 0;
}

void Exti_Init(Gpio_Base* gpio, uint8_t exti_trigger, void (*callback)(void*),
               void* arg) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
    EXTI_InitTypeDef EXTI_INIT;
    EXTI_INIT.EXTI_Line = gpio->pin;
    EXTI_INIT.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_INIT.EXTI_Trigger = exti_trigger;
    EXTI_INIT.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_INIT);
    SYSCFG_EXTILineConfig(Gpio_Get_Source_Port(gpio),
                          Gpio_Get_Source_Pin(gpio));
    EXTI_Callback[Gpio_Get_Source_Pin(gpio)] = callback;
    EXTI_Callback_Arg[Gpio_Get_Source_Pin(gpio)] = arg;
    EXTI_ClearITPendingBit(gpio->pin);
    NVIC_Configuration(Gpio_Get_Interrupt(gpio), 1, 1);
}
void EXTI0_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line0) == SET) {
        if (EXTI_Callback[0]) {
            EXTI_Callback[0](EXTI_Callback_Arg[0]);
        }
        EXTI_ClearITPendingBit(EXTI_Line0);
    }
}
void EXTI1_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line1) == SET) {
        if (EXTI_Callback[1]) {
            EXTI_Callback[1](EXTI_Callback_Arg[1]);
        }
        EXTI_ClearITPendingBit(EXTI_Line1);
    }
}
void EXTI2_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line2) == SET) {
        if (EXTI_Callback[2]) {
            EXTI_Callback[2](EXTI_Callback_Arg[2]);
        }
        EXTI_ClearITPendingBit(EXTI_Line2);
    }
}
void EXTI3_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line3) == SET) {
        if (EXTI_Callback[3]) {
            EXTI_Callback[3](EXTI_Callback_Arg[3]);
        }
        EXTI_ClearITPendingBit(EXTI_Line3);
    }
}
void EXTI4_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line4) == SET) {
        if (EXTI_Callback[4]) {
            EXTI_Callback[4](EXTI_Callback_Arg[4]);
        }
        EXTI_ClearITPendingBit(EXTI_Line4);
    }
}
void EXTI9_5_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line5) == SET) {
        if (EXTI_Callback[5]) {
            EXTI_Callback[5](EXTI_Callback_Arg[5]);
        }
        EXTI_ClearITPendingBit(EXTI_Line5);
    }
    if (EXTI_GetITStatus(EXTI_Line6) == SET) {
        if (EXTI_Callback[6]) {
            EXTI_Callback[6](EXTI_Callback_Arg[6]);
        }
        EXTI_ClearITPendingBit(EXTI_Line6);
    }
    if (EXTI_GetITStatus(EXTI_Line7) == SET) {
        if (EXTI_Callback[7]) {
            EXTI_Callback[7](EXTI_Callback_Arg[7]);
        }
        EXTI_ClearITPendingBit(EXTI_Line7);
    }
    if (EXTI_GetITStatus(EXTI_Line8) == SET) {
        if (EXTI_Callback[8]) {
            EXTI_Callback[8](EXTI_Callback_Arg[8]);
        }
        EXTI_ClearITPendingBit(EXTI_Line8);
    }
    if (EXTI_GetITStatus(EXTI_Line9) == SET) {
        if (EXTI_Callback[9]) {
            EXTI_Callback[9](EXTI_Callback_Arg[9]);
        }
        EXTI_ClearITPendingBit(EXTI_Line9);
    }
}
void EXTI15_10_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line10) == SET) {
        if (EXTI_Callback[10]) {
            EXTI_Callback[10](EXTI_Callback_Arg[10]);
        }
        EXTI_ClearITPendingBit(EXTI_Line10);
    }
    if (EXTI_GetITStatus(EXTI_Line11) == SET) {
        if (EXTI_Callback[11]) {
            EXTI_Callback[11](EXTI_Callback_Arg[11]);
        }
        EXTI_ClearITPendingBit(EXTI_Line11);
    }
    if (EXTI_GetITStatus(EXTI_Line12) == SET) {
        if (EXTI_Callback[12]) {
            EXTI_Callback[12](EXTI_Callback_Arg[12]);
        }
        EXTI_ClearITPendingBit(EXTI_Line12);
    }
    if (EXTI_GetITStatus(EXTI_Line13) == SET) {
        if (EXTI_Callback[13]) {
            EXTI_Callback[13](EXTI_Callback_Arg[13]);
        }
        EXTI_ClearITPendingBit(EXTI_Line13);
    }

    if (EXTI_GetITStatus(EXTI_Line14) == SET) {
        if (EXTI_Callback[14]) {
            EXTI_Callback[14](EXTI_Callback_Arg[14]);
        }
        EXTI_ClearITPendingBit(EXTI_Line14);
    }
    if (EXTI_GetITStatus(EXTI_Line15) == SET) {
        if (EXTI_Callback[15]) {
            EXTI_Callback[15](EXTI_Callback_Arg[15]);
        }
        EXTI_ClearITPendingBit(EXTI_Line15);
    }
}
