
#ifndef _EVENTS_H_
#define _EVENTS_H_
#include "IoT_Protocol.h"
#include "stm32f4xx.h"

#define EVENTS_QUEUE_SIZE 31
typedef enum {
    // ESP8266解析事件
    ESP8266_FRAME_PARSE,
    // 语音事件解析事件
    VOICE_FRAME_PARSE,
    // BLE事件解析事件
    BLE_FRAME_PARSE,
    // FLASH存储事件
    FLASH_EVENT,
    // 温度查询事件
    TEMP_QUERY_EVENT,
    // 日历事件
    CALENDAR_QUEUE_EVENT,
    // 系统闹钟事件
    ALARM_SYSTEM_EVENT
  
} Event_Type;
typedef struct Event_t {
    uint8_t id;
    void* data;
} Event_t;
typedef struct Flash_Event_t {
    uint8_t id;
    void* data;
    uint16_t len;
} Flash_Event_t;
typedef struct Events_t {
    uint8_t head;
    uint8_t tail;
    Event_t events[EVENTS_QUEUE_SIZE + 1];
} Event_Queue;
uint8_t Event_Pop(Event_t** ev);
uint8_t Event_Empty(void);
uint8_t Event_Push(uint16_t id, void* data);

#endif