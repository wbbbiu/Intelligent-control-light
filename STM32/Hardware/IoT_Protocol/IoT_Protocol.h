#ifndef IOT_PROTOCOL_H
#define IOT_PROTOCOL_H

#include "Usart_Func.h"
#include "config.h"

// 统计这个解析清空
typedef struct {
    uint32_t err_overflow;    // 溢出错误
    uint32_t err_length_out;  // 长度过长
    uint32_t err_tail_miss;   // 尾表示错误
    uint32_t err_crc_failed;  // crc出错
    uint32_t vaild_frames;    // 有效帧
} Protocol_State_t;
// 极其优雅的 extern 声明，让 main.ino 也能读到状态
extern Protocol_State_t protocol_state;

// 协议帧结构体 (强制1字节对齐)
#pragma pack(push, 1)
typedef struct IoT_Protocol_Frame_t {
    uint8_t head;       // 头标识
    uint8_t send_id;    // 发送方
    uint8_t recv_id;    // 接收方
    uint8_t cmd_type;   // 命令id
    uint16_t msg_len;   // 消息长度
    uint8_t payload[];  // 负载内容
} IoT_Protocol_Frame_t;

typedef struct IoT_Protocol_Buffer_t {
    volatile uint16_t head;         // 读位置
    volatile uint16_t tail;         // 写位置
    uint8_t data[IOT_RX_BUF_SIZE];  // 接受到的协议内容
    uint8_t frame[IOT_FRAME_MAX];   // 帧数据
} IoT_Protocol_Buf_t;
// crc 校验和
// tail 尾标识

#pragma pack(pop)
typedef void (*Frame_Handler_t)(IoT_Protocol_Frame_t* frame);

// 初始化
void IoT_Protocol_Init(IoT_Protocol_Buf_t* protocol);
// 读入这个协议缓冲区
void IoT_Protocol_InputByte(IoT_Protocol_Buf_t* protocol, uint8_t byte);
// 解析协议内容
void IoT_Protocol_Parse(IoT_Protocol_Buf_t* protocol,
                        Frame_Handler_t frame_handler);
// 发动数据帧
uint16_t Build_IoT_Frame(uint8_t* tx_buffer, uint16_t tx_size, uint8_t* payload,
                         uint16_t msg_len, uint8_t send_id, uint8_t recv_id,
                         uint8_t cmd_type);
#endif