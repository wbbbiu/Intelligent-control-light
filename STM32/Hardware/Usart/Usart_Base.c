#include "Usart_Base.h"

#include "Usart_Config.h"
#include "base.h"

static inline uint16_t Get_Source_Pin(uint16_t pin) {
    uint16_t ret = __builtin_ctz(pin);
    return ret;
}
static void (*usart_recv_cb[8])(uint8_t data, void* context) = {0};
static void (*usart_idle_cb[8])(void* context) = {0};
static void (*usart_tc_cb[8])(void* context) = {0};
static void (*usart_txe_cb[8])(void* context) = {0};
static void* recv_contexts[8] = {0};
static void* idle_contexts[8] = {0};
static void* tc_contexts[8] = {0};
static void* txe_contexts[8] = {0};
static inline uint8_t Get_AF_val(USART_TypeDef* usart) {
    if (usart == USART1 || usart == USART2 || usart == USART3) {
        return 0X07;
    } else if (usart == UART4 || usart == UART5 || usart == USART6) {
        return 0x08;
    }
    return 0X07;
}
static inline void usart_clock_init(USART_TypeDef* usart) {
    if (usart == USART1)
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    else if (usart == USART6)
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6, ENABLE);
    else if (usart == USART2)
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    else if (usart == USART3)
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
    else if (usart == UART4)
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);
    else if (usart == UART5)
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);
}
static inline uint8_t Get_irq(USART_TypeDef* usart) {
    if (usart == USART1)
        return USART1_IRQn;
    else if (usart == USART2)
        return USART2_IRQn;
    else if (usart == USART3)
        return USART3_IRQn;
    else if (usart == UART4)
        return UART4_IRQn;
    else if (usart == UART5)
        return UART5_IRQn;
    else if (usart == USART6)
        return USART6_IRQn;
#if defined(STM32F427_437xx)
    else if (usart == UART7)
        return UART7_IRQn;
    else if (usart == UART8)
        return UART8_IRQn;
#endif
    else
        return USART1_IRQn;
}
static inline int read_usart_config(Usart_Device* device,
                                    UsartDevice_Config* config) {
    if (config == 0) {
        return 0;
    }
    device->baud = config->baud;

    device->RX_pin = config->RX_pin;
    device->RX_port = config->RX_port;
    device->TX_pin = config->TX_pin;
    device->TX_port = config->TX_port;
    device->usart = config->usart;
    return 1;
}
void usart_base_init(Usart_Device* device, UsartDevice_Config* config) {
    if (!read_usart_config(device, config)) {
        return;
    }
    GPIO_Clock_Init(device->RX_port);
    GPIO_Clock_Init(device->TX_port);
    usart_clock_init(device->usart);

    GPIO_PinAFConfig(device->RX_port, Get_Source_Pin(device->RX_pin),
                     Get_AF_val(device->usart));
    GPIO_PinAFConfig(device->TX_port, Get_Source_Pin(device->TX_pin),
                     Get_AF_val(device->usart));

    GPIO_InitTypeDef INIT;
    INIT.GPIO_Mode = GPIO_Mode_AF;
    INIT.GPIO_OType = GPIO_OType_PP;
    INIT.GPIO_Pin = device->RX_pin;
    INIT.GPIO_PuPd = GPIO_PuPd_UP;
    INIT.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_Init(device->RX_port, &INIT);
    INIT.GPIO_Pin = device->TX_pin;
    GPIO_Init(device->TX_port, &INIT);

    USART_InitTypeDef INIT_US;
    INIT_US.USART_BaudRate = device->baud;
    INIT_US.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    INIT_US.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    INIT_US.USART_Parity = USART_Parity_No;
    INIT_US.USART_StopBits = USART_StopBits_1;
    INIT_US.USART_WordLength = USART_WordLength_8b;

    USART_Init(device->usart, &INIT_US);
    USART_Cmd(device->usart, ENABLE);
    USART_ITConfig(device->usart, USART_IT_IDLE, ENABLE);
    NVIC_Configuration(Get_irq(device->usart), 5, 0);
#if (RECV_NVIC)

    USART_ITConfig(device->usart, USART_IT_RXNE, ENABLE);
#endif
#if (SEND_NVIC)
    USART_ITConfig(device->usart, USART_IT_TC, ENABLE);
#endif
}
void usart_send_char(Usart_Device* device, uint8_t ch) {
    while (USART_GetFlagStatus(device->usart, USART_SR_TXE) == RESET);
    USART_SendData(device->usart, ch);
}
void usart_send_int(Usart_Device* device, int val) {
    if (val < 0) {
        usart_send_char(device, '-');
        val = -val;
    }
    if (val == 0) {
        usart_send_char(device, '0');
    }
    char buf[32];
    uint8_t len = 0;
    while (val) {
        buf[len++] = val % 10 + '0';
        val = val / 10;
    }
    while (len--) {
        usart_send_char(device, buf[len]);
    }
}
void usart_send_str(Usart_Device* device, char* str) {
    while (*str) {
        usart_send_char(device, *str++);
    }
}
// int fputc(int ch, FILE *f){
//      while(USART_GetFlagStatus(USART1,USART_SR_TXE)==RESET);
//      USART_SendData(USART1,(uint8_t)ch);
//      return ch;
// }
#if (RECV_NVIC)
void usart_recv_cb_register(Usart_Device* device,
                            void (*func)(uint8_t data, void* context),
                            void* context) {
    // print_str(0,4,"rigister:");
    if (device->usart == USART1) {
        usart_recv_cb[0] = func;
        recv_contexts[0] = context;
    } else if (device->usart == USART2) {
        // print_str(0,5,"rigister sucee:");
        usart_recv_cb[1] = func;
        recv_contexts[1] = context;
    } else if (device->usart == USART3) {
        usart_recv_cb[2] = func;
        recv_contexts[2] = context;
    } else if (device->usart == UART4) {
        usart_recv_cb[3] = func;
        recv_contexts[3] = context;
    } else if (device->usart == UART5) {
        usart_recv_cb[4] = func;
        recv_contexts[4] = context;
    } else if (device->usart == USART6) {
        usart_recv_cb[5] = func;
        recv_contexts[5] = context;
    } else if (device->usart == UART7) {
        usart_recv_cb[6] = func;
        recv_contexts[6] = context;
    } else if (device->usart == UART8) {
        usart_recv_cb[7] = func;
        recv_contexts[7] = context;
    }
}
#endif

#if (RECV_IDLE)
void usart_idle_cb_register(Usart_Device* device, void (*func)(void* context),
                            void* context) {
    (void)device->usart->SR;
    (void)device->usart->DR;
    if (device->usart == USART1) {
        usart_idle_cb[0] = func;
        idle_contexts[0] = context;
    } else if (device->usart == USART2) {
        // print_str(0,5,"rigister sucee:");
        usart_idle_cb[1] = func;
        idle_contexts[1] = context;
    } else if (device->usart == USART3) {
        usart_idle_cb[2] = func;
        idle_contexts[2] = context;
    } else if (device->usart == UART4) {
        usart_idle_cb[3] = func;
        idle_contexts[3] = context;
    } else if (device->usart == UART5) {
        usart_idle_cb[4] = func;
        idle_contexts[4] = context;
    } else if (device->usart == USART6) {
        usart_idle_cb[5] = func;
        idle_contexts[5] = context;
    } else if (device->usart == UART7) {
        usart_idle_cb[6] = func;
        idle_contexts[6] = context;
    } else if (device->usart == UART8) {
        usart_idle_cb[7] = func;
        idle_contexts[7] = context;
    }
    USART_ClearITPendingBit(device->usart, USART_IT_IDLE);
    USART_ITConfig(device->usart, USART_IT_IDLE, ENABLE);
}
#endif
#if (SEND_TC_NVIC)
void usart_tc_cb_register(Usart_Device* device, void (*func)(void* context),
                          void* context) {
    if (device->usart == USART1) {
        usart_tc_cb[0] = func;
        tc_contexts[0] = context;
    } else if (device->usart == USART2) {
        usart_tc_cb[1] = func;
        tc_contexts[1] = context;
    } else if (device->usart == USART3) {
        usart_tc_cb[2] = func;
        tc_contexts[2] = context;
    } else if (device->usart == UART4) {
        usart_tc_cb[3] = func;
        tc_contexts[3] = context;
    } else if (device->usart == UART5) {
        usart_tc_cb[4] = func;
        tc_contexts[4] = context;
    } else if (device->usart == USART6) {
        usart_tc_cb[5] = func;
        tc_contexts[5] = context;
    } else if (device->usart == UART7) {
        usart_tc_cb[6] = func;
        tc_contexts[6] = context;
    } else if (device->usart == UART8) {
        usart_tc_cb[7] = func;
        tc_contexts[7] = context;
    }
    USART_ITConfig(device->usart, USART_IT_TC, ENABLE);
}
#endif
#if (SEND_TXE_NVIC)
void usart_txe_cb_register(Usart_Device* device, void (*func)(void* context),
                           void* context) {
    if (device->usart == USART1) {
        usart_txe_cb[0] = func;
        txe_contexts[0] = context;
    } else if (device->usart == USART2) {
        usart_txe_cb[1] = func;
        txe_contexts[1] = context;
    } else if (device->usart == USART3) {
        usart_txe_cb[2] = func;
        txe_contexts[2] = context;
    } else if (device->usart == UART4) {
        usart_txe_cb[3] = func;
        txe_contexts[3] = context;
    } else if (device->usart == UART5) {
        usart_txe_cb[4] = func;
        txe_contexts[4] = context;
    } else if (device->usart == USART6) {
        usart_txe_cb[5] = func;
        txe_contexts[5] = context;
    } else if (device->usart == UART7) {
        usart_txe_cb[6] = func;
        txe_contexts[6] = context;
    } else if (device->usart == UART8) {
        usart_txe_cb[7] = func;
        txe_contexts[7] = context;
    }
    USART_ITConfig(device->usart, USART_IT_TXE, ENABLE);
}
#endif
#if (!(OCCUPIED_USED_USART & 0X01))
void USART1_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(USART1, USART_IT_IDLE) != RESET) {
        (void)USART1->SR;
        (void)USART1->DR;
        if (usart_idle_cb[0]) {
            usart_idle_cb[0](idle_contexts[0]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(USART1, USART_IT_TC) != RESET) {
        if (usart_tc_cb[0]) {
            usart_tc_cb[0](tc_contexts[0]);
        }
        USART_ClearITPendingBit(USART1, USART_IT_TC);
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(USART1, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[0]) {
            usart_txe_cb[0](txe_contexts[0]);
        }
        USART_ClearITPendingBit(USART1, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(USART1, USART_FLAG_ORE) != RESET) {
        uint16_t temp = USART1->SR;
        temp = USART1->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(USART1);
        if (usart_recv_cb[0]) {
            usart_recv_cb[0](data, recv_contexts[0]);
        }
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
#endif
}
#endif
#if (!(OCCUPIED_USED_USART & 0X02))
void USART2_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(USART2, USART_IT_IDLE) != RESET) {
        (void)USART2->SR;
        (void)USART2->DR;
        if (usart_idle_cb[1]) {
            usart_idle_cb[1](idle_contexts[1]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(USART2, USART_IT_TC) != RESET) {
        if (usart_tc_cb[1]) {
            usart_tc_cb[1](tc_contexts[1]);
        }
        USART_ClearITPendingBit(USART2, USART_IT_TC);
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(USART2, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[1]) {
            usart_txe_cb[1](txe_contexts[1]);
        }
        USART_ClearITPendingBit(USART2, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(USART2, USART_FLAG_ORE) != RESET) {
        uint16_t temp = USART2->SR;
        temp = USART2->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(USART2, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(USART2);
        if (usart_recv_cb[1]) {
            usart_recv_cb[1](data, recv_contexts[1]);
        }
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
#endif
}
#endif
#if (!(OCCUPIED_USED_USART & 0X04))
void USART3_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(USART3, USART_IT_IDLE) != RESET) {
        (void)USART3->SR;
        (void)USART3->DR;
        if (usart_idle_cb[2]) {
            usart_idle_cb[2](idle_contexts[2]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(USART3, USART_IT_TC) != RESET) {
        if (usart_tc_cb[2]) {
            usart_tc_cb[2](tc_contexts[2]);
        }
        USART_ClearITPendingBit(USART3, USART_IT_TC);
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(USART3, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[2]) {
            usart_txe_cb[2](txe_contexts[2]);
        }
        USART_ClearITPendingBit(USART3, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(USART3, USART_FLAG_ORE) != RESET) {
        uint16_t temp = USART3->SR;
        temp = USART3->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(USART3, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(USART3);
        if (usart_recv_cb[2]) {
            usart_recv_cb[2](data, recv_contexts[2]);
        }
        USART_ClearITPendingBit(USART3, USART_IT_RXNE);
    }
#endif
}
#endif
#if (!(OCCUPIED_USED_USART & 0X08))
void UART4_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(UART4, USART_IT_IDLE) != RESET) {
        (void)UART4->SR;
        (void)UART4->DR;
        if (usart_idle_cb[3]) {
            usart_idle_cb[3](idle_contexts[3]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(UART4, USART_IT_TC) != RESET) {
        if (usart_tc_cb[3]) {
            usart_tc_cb[3](tc_contexts[3]);
        }
        USART_ClearITPendingBit(UART4, USART_IT_TC);
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(UART4, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[3]) {
            usart_txe_cb[3](txe_contexts[3]);
        }
        USART_ClearITPendingBit(UART4, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(UART4, USART_FLAG_ORE) != RESET) {
        uint16_t temp = UART4->SR;
        temp = UART4->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(UART4, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(UART4);
        if (usart_recv_cb[3]) {
            usart_recv_cb[3](data, recv_contexts[3]);
        }
        USART_ClearITPendingBit(UART4, USART_IT_RXNE);
    }
#endif
}
#endif
#if (!(OCCUPIED_USED_USART & 0X10))
void UART5_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(UART5, USART_IT_IDLE) != RESET) {
        (void)UART5->SR;
        (void)UART5->DR;
        if (usart_idle_cb[4]) {
            usart_idle_cb[4](idle_contexts[4]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(UART5, USART_IT_TC) != RESET) {
        if (usart_tc_cb[4]) {
            usart_tc_cb[4](tc_contexts[4]);
        }
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(UART5, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[4]) {
            usart_txe_cb[4](txe_contexts[4]);
        }
        USART_ClearITPendingBit(UART5, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(UART5, USART_FLAG_ORE) != RESET) {
        uint16_t temp = UART5->SR;
        temp = UART5->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(UART5, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(UART5);
        if (usart_recv_cb[4]) {
            usart_recv_cb[4](data, recv_contexts[4]);
        }
        USART_ClearITPendingBit(UART5, USART_IT_RXNE);
    }
#endif
}
#endif
#if (!(OCCUPIED_USED_USART & 0X20))
void USART6_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(USART6, USART_IT_IDLE) != RESET) {
        (void)USART6->SR;
        (void)USART6->DR;
        if (usart_idle_cb[5]) {
            usart_idle_cb[5](idle_contexts[5]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(USART6, USART_IT_TC) != RESET) {
        if (usart_tc_cb[5]) {
            usart_tc_cb[5](tc_contexts[5]);
        }
        USART_ClearITPendingBit(USART6, USART_IT_TC);
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(USART6, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[5]) {
            usart_txe_cb[5](txe_contexts[5]);
        }
        USART_ClearITPendingBit(USART6, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(USART6, USART_FLAG_ORE) != RESET) {
        uint16_t temp = USART6->SR;
        temp = USART6->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(USART6, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(USART6);
        if (usart_recv_cb[5]) {
            usart_recv_cb[5](data, recv_contexts[5]);
        }
        USART_ClearITPendingBit(USART6, USART_IT_RXNE);
    }
#endif
}
#endif
#if (!(OCCUPIED_USED_USART & 0X40))
void UART7_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(UART7, USART_IT_IDLE) != RESET) {
        (void)UART7->SR;
        (void)UART7->DR;
        if (usart_idle_cb[6]) {
            usart_idle_cb[6](idle_contexts[6]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(UART7, USART_IT_TC) != RESET) {
        if (usart_tc_cb[6]) {
            usart_tc_cb[6](tc_contexts[6]);
        }
        USART_ClearITPendingBit(UART7, USART_IT_TC);
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(UART7, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[6]) {
            usart_txe_cb[6](txe_contexts[6]);
        }
        USART_ClearITPendingBit(UART7, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(UART7, USART_FLAG_ORE) != RESET) {
        uint16_t temp = UART7->SR;
        temp = UART7->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(UART7, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(UART7);
        if (usart_recv_cb[6]) {
            usart_recv_cb[6](data, recv_contexts[6]);
        }
        USART_ClearITPendingBit(UART7, USART_IT_RXNE);
    }
#endif
}
#endif
#if (!(OCCUPIED_USED_USART & 0X80))
void UART8_IRQHandler(void) {
#if RECV_IDLE
    if (USART_GetITStatus(UART8, USART_IT_IDLE) != RESET) {
        (void)UART8->SR;
        (void)UART8->DR;
        if (usart_idle_cb[7]) {
            usart_idle_cb[7](idle_contexts[7]);
        }
    }
#endif
#if SEND_TC_NVIC
    if (USART_GetITStatus(UART8, USART_IT_TC) != RESET) {
        if (usart_tc_cb[7]) {
            usart_tc_cb[7](tc_contexts[7]);
        }
        USART_ClearITPendingBit(UART8, USART_IT_TC);
    }
#endif
#if SEND_TXE_NVIC
    if (USART_GetITStatus(UART8, USART_IT_TXE) != RESET) {
        if (usart_txe_cb[7]) {
            usart_txe_cb[7](txe_contexts[7]);
        }
        USART_ClearITPendingBit(UART8, USART_IT_TXE);
    }
#endif
    if (USART_GetFlagStatus(UART8, USART_FLAG_ORE) != RESET) {
        uint16_t temp = UART8->SR;
        temp = UART8->DR;
        (void)temp;
    }
#if RECV_NVIC
    if (USART_GetITStatus(UART8, USART_IT_RXNE) == SET) {
        uint8_t data = (uint8_t)USART_ReceiveData(UART8);
        if (usart_recv_cb[7]) {
            usart_recv_cb[7](data, recv_contexts[7]);
        }
        USART_ClearITPendingBit(UART8, USART_IT_RXNE);
    }
#endif
}

#endif
