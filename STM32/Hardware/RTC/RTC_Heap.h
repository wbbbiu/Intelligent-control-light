#ifndef __RTC_HEAP_H__
#define __RTC_HEAP_H__
#include "RTC_Base.h"
#include "RTC_Config.h"
#include "stdlib.h"
#define MAX_PRIORITY UINT32_MAX  // 最大优先级值
// 把闹钟时间和当前时间比较闹钟时间小返回-1,相等返回0,大于返回大于0
static inline int Compare_Now(AlarmRule_t* alarm) {
    RTC_DataTime_t now;
    RTCBase_GetTime(&now);
    if (alarm->year < now.year) return -1;
    if (alarm->year > now.year) return 1;
    if (alarm->month < now.month) return -1;
    if (alarm->month > now.month) return 1;
    if (alarm->day < now.day) return -1;
    if (alarm->day > now.day) return 1;
    if (alarm->hour < now.hour) return -1;
    if (alarm->hour > now.hour) return 1;
    if (alarm->minute < now.minute) return -1;
    if (alarm->minute > now.minute) return 1;
    if (alarm->second < now.second) return -1;
    if (alarm->second > now.second) return 1;
    return 0;
}
uint32_t CacuclateFireTs(AlarmRule_t* alarm, RTC_DataTime_t* now_time);
uint32_t SysAlarm_CacuclateFireTs(AlarmRule_t* alarm, RTC_DataTime_t* now_time);
static inline void AlarmPriority_Swap(AlarmPriority_t* a, AlarmPriority_t* b) {
    AlarmPriority_t temp = *a;
    *a = *b;
    *b = temp;
}
void RTC_Heap_build();
int RTC_Heap_Top(AlarmPriority_t* priority);
int Rtc_Heap_Pop(AlarmPriority_t* priority);
uint8_t Rtc_Heap_Push(const AlarmPriority_t* priority);
extern RTC_AlarmPriority_t alarm_heap;
#endif