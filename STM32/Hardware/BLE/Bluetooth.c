#include "Bluetooth.h"

#include <stdio.h>
#include <string.h>

#include "Bluetooth_config.h"
#include "Events.h"
#include "IoT_Usart.h"
#include "Usart_Func.h"
#include "base.h"
#include "flash_config.h"
#include "json.h"

// 蓝牙接收DMA缓冲区
static uint8_t dma_rx_buf[BLE_RX_DMA_BUF_SIZE];
// 蓝牙发送DMA缓冲区
static uint8_t dma_tx_buf[BLE_TX_DMA_BUF_SIZE];
// 蓝牙串口配置
static UsartFunc_Config usart_config = {0};
// 蓝牙串口协议
IoT_Usart_t ble_IoT;
// 记录蓝牙接受DMA缓冲区的写入位置
static uint16_t last_write_pos = 0;
// JSON对象,注意不存储这个对象,只是用于解析JSON字符串
JsonObj_t json;
// DMA中断通道映射表
static uint8_t Dma_Irq_Channel[8] = {
    DMA1_Stream0_IRQn, DMA1_Stream1_IRQn, DMA1_Stream2_IRQn, DMA1_Stream3_IRQn,
    DMA1_Stream4_IRQn, DMA1_Stream5_IRQn, DMA1_Stream6_IRQn, DMA1_Stream7_IRQn};
// 获取DMA中断通道对应的中断号
static inline uint8_t Get_Dma_Irq_Channel(DMA_Stream_TypeDef* dma_channel) {
    uint32_t base = (uint32_t)dma_channel;
    uint32_t index = (base - (uint32_t)(DMA1_Stream0)) / 0x18;
    return Dma_Irq_Channel[index];
}
// 蓝牙配置加载函数,用于加载蓝牙的串口,DMA,中断配置
static inline void BLE_Config_Load() {
    UsartDevice_Config* usart_device_config = &usart_config.usart_config;
    Dma_Arg* usart_rx_dma_arg = &usart_config.rx_dma_arg;
    Dma_Arg* usart_tx_dma_arg = &usart_config.tx_dma_arg;
    // 串口配置
    usart_device_config->RX_port = BLE_RX_PORT;
    usart_device_config->TX_port = BLE_TX_PORT;
    usart_device_config->RX_pin = BLE_RX_PIN;
    usart_device_config->TX_pin = BLE_TX_PIN;
    usart_device_config->baud = BLE_BAUD;
    usart_device_config->usart = BLE_USART;
    // 串口读DMA配置
    usart_rx_dma_arg->dma_stream = BLE_RX_DMA_STREAM;
    usart_rx_dma_arg->dma_mem_addr = (uint32_t)dma_rx_buf;
    usart_rx_dma_arg->dma_periph_addr = (uint32_t)BLE_PER_ADDR;
    usart_rx_dma_arg->dma_buf_size = BLE_RX_DMA_BUF_SIZE;
    usart_rx_dma_arg->dma_priority = 1;
    usart_rx_dma_arg->channel = BLE_RX_DMA_CHANNEL;
    // 串口写DMA配置
    usart_tx_dma_arg->dma_stream = BLE_TX_DMA_STREAM;
    usart_tx_dma_arg->dma_mem_addr = (uint32_t)dma_tx_buf;
    usart_tx_dma_arg->dma_periph_addr = (uint32_t)BLE_PER_ADDR;
    usart_tx_dma_arg->dma_buf_size = BLE_TX_DMA_BUF_SIZE;
    usart_tx_dma_arg->dma_priority = 1;
    usart_tx_dma_arg->channel = BLE_TX_DMA_CHANNEL;
}
// DMA 接收中断处理函数,需要对比上一次接受位置判断是否环形接收
static inline void DMA_PushNewData(void) {
    uint16_t now_pos =
        BLE_RX_DMA_BUF_SIZE - DMA_GetCurrDataCounter(BLE_RX_DMA_STREAM);
    if (now_pos == last_write_pos) {  // 未收到新数据
        return;
    }
    // 当前位置大于上一次位置还没出现环形直接搬运数据
    if (now_pos > last_write_pos) {
        for (int i = last_write_pos; i < now_pos; i++) {
            IoT_Protocol_InputByte(&ble_IoT.protocol, dma_rx_buf[i]);
        }
    } else {  // 出现环形接收,需要分两次搬运数据
        for (int i = last_write_pos; i < BLE_RX_DMA_BUF_SIZE; i++) {
            IoT_Protocol_InputByte(&ble_IoT.protocol, dma_rx_buf[i]);
        }
        for (int i = 0; i < now_pos; i++) {
            IoT_Protocol_InputByte(&ble_IoT.protocol, dma_rx_buf[i]);
        }
    }
    last_write_pos = now_pos;
    Event_Push(BLE_FRAME_PARSE, &ble_IoT.protocol);
}
static inline void BLE_Send_success() {
    char ret_buf[128] = {0};
    snprintf(ret_buf, sizeof(ret_buf), "{\"code\": 200, \"msg\": \"success\"}");
    UsartFunc_Send(&ble_IoT.usart_func, (uint8_t*)ret_buf, strlen(ret_buf));
}
// 蓝牙指令内容非常简单只包含这个链接测试指令和更改wifi信息指令
void BLE_Frame_Handler(IoT_Protocol_Frame_t* frame) {
    // 如果是蓝牙测试指令,接受到直接返回成功响应
    if (frame->cmd_type == BLE_WIFI_CON) {
        BLE_Send_success();
        return;
    }
    // 如果是更改wifi信息指令,接受到解析JSON字符串,并提取wifi名称和密码
    if (frame->cmd_type == WIFI_INFO) {
        if (Json_ParseRoot((char*)frame->payload, frame->msg_len, &json)) {
            int ret = 1;
            ret &= JsonObj_GetString(&json, "wifi_name", wifi_config.wifi_name,
                                     WIFI_NAME_SIZE);
            ret &= JsonObj_GetString(&json, "wifi_password",
                                     wifi_config.wifi_password,
                                     WIFI_PASSWORD_SIZE);
            if (ret) {
                BLE_Send_success();
                return;
            }
        }
        char ret_buf[128] = {0};
        snprintf(ret_buf, sizeof(ret_buf),
                 "{\"code\": 400, \"msg\": \"parse error\"}");
        UsartFunc_Send(&ble_IoT.usart_func, (uint8_t*)ret_buf, strlen(ret_buf));
        return;
    }
}
void BLE_Idle_Handler(void* context) { DMA_PushNewData(); }
void Bluetooth_Init() {
    BLE_Config_Load();
    UsartFunc_t* usart = &ble_IoT.usart_func;
    UsartFunc_Init(usart, BLE_Idle_Handler, NULL, &usart_config);
    NVIC_Configuration(Get_Dma_Irq_Channel(BLE_RX_DMA_STREAM), 0, 2);
}