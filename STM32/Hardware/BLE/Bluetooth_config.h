#ifndef __BLUETOOTH_CONFIG_H__
#define __BLUETOOTH_CONFIG_H__
#include "Usart_Base.h"
#include "config.h"
#define BLE_RX_PORT GPIOC
#define BLE_RX_PIN GPIO_Pin_11
#define BLE_TX_PORT GPIOC
#define BLE_TX_PIN GPIO_Pin_10
#define BLE_BAUD 9600
#define BLE_USART UART4
#define BLE_PER_ADDR ((uint32_t)&UART4->DR)
#define BLE_RX_DMA_CHANNEL DMA_Channel_4
#define BLE_RX_DMA_STREAM DMA1_Stream2
#define BLE_TX_DMA_CHANNEL DMA_Channel_4
#define BLE_TX_DMA_STREAM DMA1_Stream4
#define BLE_TX_DMA_BUF_SIZE 512
#define BLE_RX_DMA_BUF_SIZE 512
// 蓝牙指令类型,接受到的蓝牙指令类型
typedef enum Ble_CMD {
    BLE_WIFI_CON = 0,  // 蓝牙连接测试
    WIFI_INFO = 1,     // 查询wifi信息
} Ble_CMD;
#endif