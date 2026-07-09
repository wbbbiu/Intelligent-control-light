#ifndef _RTC_FUNC_H_
#define _RTC_FUNC_H_
#include "RTC_Base.h"
#include "RTC_Config.h"
#include "RTC_Heap.h"
#include "base.h"
#include "stm32f4xx.h"

#define ALARM_GPIO GPIOC
#define ALARM_PIN GPIO_Pin_0
// 闹钟初始化
void RTCFunc_Alarm_Init(RTC_DataTime_t* time);
// 闹钟插入
int RTCFunc_Alarm_Insert(AlarmRule_t* alarm);
// 闹钟修改
uint32_t RTCFunc_Alarm_Modify(uint8_t alarm_slot, AlarmRule_t* alarm);
// 闹钟删除
uint8_t RTCFunc_Alarm_Delete(uint8_t alarm_slot);
// 设置最近的一个闹钟
int RTCFunc_SetLast_Alarm(void);
void RTCFunc_Enable();
void Alarm_OFF();
void RTC_Load_Failed();
void system_alarm_task();
extern RTC_Alarm_t alarm_slots;

// 闹钟管理器
#endif