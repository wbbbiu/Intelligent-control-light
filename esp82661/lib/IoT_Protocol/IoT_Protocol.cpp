#include "HardwareSerial.h"
#include "IoT_Protocol.hpp"
#define IOT_HEADER_LEN 6 //协议结构体头大小
#define IOT_MIN_FRAME_LEN 9 //协议最小长度
static IoT_Protocol_Buf_t protocol_buffer;
// 实例化全局状态记录器
Protocol_State_t protocol_state = {0}; 
//环形数组操作函数
//获得读索引移动offset后的下标
static inline uint16_t rb_index(uint16_t offset){
     return (protocol_buffer.head+offset)&(IOT_RX_BUF_SIZE-1);
}
//获得读索引移动offset后的元素
static inline uint8_t rb_peek(uint16_t offset){
  return protocol_buffer.data[rb_index(offset)];
}
//读索引跳过peek个元素
static inline void rb_drop(uint16_t peek){
  protocol_buffer.head=(protocol_buffer.head+peek)&(IOT_RX_BUF_SIZE-1);
}
//获得可用空间
static inline uint16_t rb_available(){
  uint16_t len=(protocol_buffer.tail-protocol_buffer.head+IOT_RX_BUF_SIZE)&(IOT_RX_BUF_SIZE-1);
  return len;
}

static inline uint16_t index_move(uint16_t index,uint16_t offset){
  return (index+offset)&(IOT_RX_BUF_SIZE-1);
}
static inline void printHex(const uint8_t* data, int len) {
    for (int i = 0; i < len; i++) {
        // 每个字节打印成 2 位 16 进制，中间空格分开
        Serial1.printf("%02X ", data[i]);
    }
    Serial1.println();  // 换行
}
void Print_Data(){
    printHex(protocol_buffer.data,protocol_buffer.tail);
}
// CRC 计算实现
uint16_t CRC16_RingCalculate(uint8_t *data,uint16_t start_index, uint16_t len) {
  uint16_t crc = 0xFFFF;
  uint16_t index=start_index;
  for(int i=0;i<len;i++){
    crc^=(uint16_t)data[index];
    index=index_move(index,1);
    for(int j=0;j<8;j++){
      if(crc&0x0001){
        crc>>=1;
          crc^=0xA001;
      }else{
        crc>>=1;
      }
    }
  }
  return crc;
}
uint16_t CRC16_Calculate(uint8_t *data, uint16_t len){
   uint16_t crc = 0xFFFF;
  for(int i=0;i<len;i++){
    crc^=(uint16_t)data[i];
    for(int j=0;j<8;j++){
      if(crc&0x0001){
        crc>>=1;
          crc^=0xA001;
      }else{
        crc>>=1;
      }
    }
  }
  return crc;
}
void IoT_Protocol_Init(void){
  memset(&protocol_buffer,0,sizeof(protocol_buffer));
  memset(&protocol_state, 0, sizeof(protocol_state));
}
//环形缓冲区读入一个字节
void IoT_Protocol_InputByte(uint8_t byte){
  uint16_t next=(protocol_buffer.tail+1)&(IOT_RX_BUF_SIZE-1);
  if(next==protocol_buffer.head){
    protocol_state.err_overflow++;
    protocol_buffer.head = (protocol_buffer.head + 1) & (IOT_RX_BUF_SIZE - 1);
  }
  protocol_buffer.data[protocol_buffer.tail]=byte;
  protocol_buffer.tail=next;
}
//协议解析

void IoT_Protocol_Parse(Frame_Handler_t frame_handler){
 // Serial1.println("prase");
     uint8_t *data=protocol_buffer.data;//缓冲区
     while(rb_available()>=IOT_MIN_FRAME_LEN){//最小长度都没有
      if(data[rb_index(0)]!=0xAA){//头标识错误
        rb_drop(1);//继续扫描下一个字节
        continue;
      }
      uint16_t msg_len=(uint16_t)rb_peek(4)|((uint16_t)rb_peek(5)<<8);//计算整个消息长度,结构体+消息长度
      uint16_t body_len=msg_len+IOT_HEADER_LEN;
      uint16_t frame_len=body_len+2+1;//加上2个字节的校验和和尾部表示
      if(frame_len>IOT_FRAME_MAX){//消息长度+2字节CRC+1字节尾标识大于说明不合理的数据
        protocol_state.err_length_out++;
        rb_drop(1);
        continue;
      }
      if(frame_len>rb_available()){//消息长度+2字节CRC+1字节尾标识大于剩余长度说明被截断
        break;
      }
      if(data[rb_index(frame_len-1)]!=0x55){//尾标识错误
        protocol_state.err_tail_miss++;
        rb_drop(1);
        continue;
      }
      uint16_t crc=(uint16_t)rb_peek(body_len)|((uint16_t)rb_peek(body_len+1)<<8);//提取CRC
      uint16_t now_crc=CRC16_RingCalculate(data,protocol_buffer.head,body_len);//计算CRC
      if(crc!=now_crc){//CRC校验失败
        rb_drop(1);
        protocol_state.err_crc_failed++;
        continue;
      }
      //读取出这个完整数据帧先读出当前前面部分,在读出环形部分
      for(int i=0;i<body_len;i++){
        protocol_buffer.frame[i]=rb_peek(i);
      }
      if (frame_handler != NULL) {
       frame_handler((IoT_Protocol_Frame_t*)protocol_buffer.frame);
     }
      protocol_state.vaild_frames++;
      rb_drop(frame_len);
     }
    
	 //总体事件计数
  
     uint32_t total_events = protocol_state.vaild_frames   + protocol_state.err_length_out + protocol_state.err_tail_miss   + 
                            protocol_state.err_crc_failed;
      if(total_events>60){
        uint32_t total_err=total_events-protocol_state.vaild_frames;//错误事件总数
        uint8_t err_rate=total_err*100/total_events;//计算错误率
        if(err_rate>15){
		  // 错误率过高，触发报警机制
		  // 这里可以添加报警代码，例如点亮一个LED，发送警报消息等
        }
      }
}
uint16_t Build_IoT_Frame(uint8_t *tx_buffer, uint16_t tx_size,uint8_t *payload,uint16_t msg_len,uint8_t send_id,uint8_t recv_id,uint8_t cmd_type){
  uint16_t frame_len = IOT_HEADER_LEN + msg_len + 2 + 1;
  if(frame_len>tx_size){
    return 0;
  }
  if(frame_len>IOT_FRAME_MAX){
    return 0;
  }
  if(msg_len>0&&payload==NULL){
    return 0;
  }
	 uint16_t index = 0;
    tx_buffer[index++] = 0xAA;
    tx_buffer[index++] = send_id;
    tx_buffer[index++] = recv_id;
    tx_buffer[index++] = cmd_type;

    tx_buffer[index++] = (uint8_t)(msg_len & 0xFF);
    tx_buffer[index++] = (uint8_t)((msg_len >> 8) & 0xFF);

    if (msg_len > 0) {
        memcpy(&tx_buffer[index], payload, msg_len);
        index += msg_len;
    }

    uint16_t check_sum = CRC16_Calculate(tx_buffer, index);
    tx_buffer[index++] = (uint8_t)(check_sum & 0xFF);
    tx_buffer[index++] = (uint8_t)((check_sum >> 8) & 0xFF);
    tx_buffer[index++] = 0x55;
	return index;
}