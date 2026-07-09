#ifndef _RTC_BASE_H_
#define _RTC_BASE_H_
#include "stm32f4xx.h"
#define MATCH_WEEK 1
#define MATCH_DAY 2
typedef void (*Task_t)(void*);
typedef struct RTC_DataTime_t {
    uint16_t year;    // 年份
    uint8_t month;    // 月份
    uint8_t day;      // 天
    uint8_t hour;     // 小时
    uint8_t minute;   // 分钟
    uint8_t second;   // 秒
    uint8_t weekday;  // 星期
} RTC_DataTime_t;
void RTCBase_Init(const RTC_DataTime_t* time);
void RTCBase_SetTime(const RTC_DataTime_t* time);
void RTCBase_GetTime(RTC_DataTime_t* time);
void RTCBase_SetAlarm(const RTC_DataTime_t* alarm, uint8_t mode);
void RTCBase_CloseAlarm(void);
void RTC_Nvic_Register(Task_t task, void* arg);
//

#endif