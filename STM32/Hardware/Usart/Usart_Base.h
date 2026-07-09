#ifndef usart_base_H
#define usart_base_H
#include "stm32f4xx.h"

extern char buf[64];
typedef struct UsartDevice_Config {
    GPIO_TypeDef* RX_port;
    GPIO_TypeDef* TX_port;
    uint16_t RX_pin;
    uint16_t TX_pin;
    uint32_t baud;
    USART_TypeDef* usart;
} UsartDevice_Config;
typedef struct Usart_Device {
    GPIO_TypeDef* RX_port;
    GPIO_TypeDef* TX_port;
    uint16_t RX_pin;
    uint16_t TX_pin;
    uint32_t baud;
    USART_TypeDef* usart;
} Usart_Device;
void usart_base_init(Usart_Device* device, UsartDevice_Config* config);
void usart_send_char(Usart_Device* device, uint8_t ch);
void usart_send_int(Usart_Device* device, int val);
void usart_send_str(Usart_Device* device, char* str);
void usart_recv_cb_register(Usart_Device* device,
                            void (*func)(uint8_t data, void* context),
                            void* context);
void usart_idle_cb_register(Usart_Device* device, void (*func)(void* context),
                            void* context);
void usart_tc_cb_register(Usart_Device* device, void (*func)(void* context),
                          void* context);
void usart_txe_cb_register(Usart_Device* device, void (*func)(void* context),
                           void* context);
#endif