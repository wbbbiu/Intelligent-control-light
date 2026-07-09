#ifndef ESP8266_CORE_H__
#define ESP8266_CORE_H__

#include "IoT_Protocol.h"
extern uint8_t time_check;
void ESP8266_Init();
void ESP8266_Temp();
void ESP8266_Calendar();
void ESP8266_Property_Post();
void ESP8266_Start(const char* ssid, const char* password);
void ESP8266_Frame_Handler(IoT_Protocol_Frame_t* frame);
// 时间校验
void ESP8266_Time_Check();
extern uint16_t wifi_connected;
#endif