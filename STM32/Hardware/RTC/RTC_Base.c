#include "RTC_Base.h"

#include "base.h"

#define FIRST_INIT 0x32F2
#define RTC_ALARM_REG RTC_BKP0R
Task_t rtc_task;
void* rtc_arg;
static inline void RTC_Nvic_Init() {
    EXTI_InitTypeDef EXTI_INIT;
    EXTI_StructInit(&EXTI_INIT);
    EXTI_INIT.EXTI_Line = EXTI_Line17;
    EXTI_INIT.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_INIT.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_INIT.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_INIT);
    NVIC_Configuration(RTC_Alarm_IRQn, 0, 0);
}
void RTC_Nvic_Register(Task_t task, void* arg) {
    rtc_task = task;
    rtc_arg = arg;
}
void RTC_Alarm_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line17) == SET) {
        rtc_task(rtc_arg);
        EXTI_ClearITPendingBit(EXTI_Line17);  // 清除RTC中断标志位17
        RTC_ClearFlag(RTC_FLAG_ALRAF);        // 清除闹钟标志位
    }
}
void RTCBase_SetTime(const RTC_DataTime_t* time) {
    PWR_BackupAccessCmd(ENABLE);  // 使能备份域访问
    RTC_WaitForSynchro();         // 等待RTC就绪
    RTC_DateTypeDef DATA_INIT;
    DATA_INIT.RTC_Year = time->year % 100;
    DATA_INIT.RTC_Month = time->month;
    DATA_INIT.RTC_Date = time->day;
    DATA_INIT.RTC_WeekDay = time->weekday;
    RTC_SetDate(RTC_Format_BIN, &DATA_INIT);
    RTC_TimeTypeDef TIME_INIT;
    TIME_INIT.RTC_Hours = time->hour;
    TIME_INIT.RTC_Minutes = time->minute;
    TIME_INIT.RTC_Seconds = time->second;
    RTC_SetTime(RTC_Format_BIN, &TIME_INIT);
}
void RTC_Frist_Init(const RTC_DataTime_t* time) {
    PWR_BackupAccessCmd(ENABLE);                          // 使能备份域访问
    RCC_LSEConfig(RCC_LSE_ON);                            // 使能LSE
    while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);  // 等待LSE就绪
    RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);  // 选择LSE作为RTC时钟源
    RCC_RTCCLKCmd(ENABLE);                   // 使能RTC时钟源
    RTC_InitTypeDef INIT;
    RTC_StructInit(&INIT);
    INIT.RTC_SynchPrediv = 255;
    INIT.RTC_AsynchPrediv = 127;
    INIT.RTC_HourFormat = RTC_HourFormat_24;
    RTC_Init(&INIT);
    RTCBase_SetTime(time);
    RTC_WriteBackupRegister(RTC_ALARM_REG, FIRST_INIT);
}
void RTCBase_Init(const RTC_DataTime_t* time) {
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);  // PWR时钟使能
    if (RTC_ReadBackupRegister(RTC_ALARM_REG) !=
        FIRST_INIT) {  // 如果还没进行第一次初始化
        RTC_Frist_Init(time);
    } else {
        PWR_BackupAccessCmd(ENABLE);  // 使能备份域访问
        RTC_WaitForSynchro();
        RTC_ClearFlag(RTC_FLAG_ALRAF);        // 清除闹钟标志位
        EXTI_ClearITPendingBit(EXTI_Line17);  // 清除RTC中断标志位17
        RTCBase_SetTime(time);
    }
    RTC_Nvic_Init();
    RTC_ITConfig(RTC_IT_ALRA, ENABLE);  // 使能闹钟中断
}

void RTCBase_GetTime(RTC_DataTime_t* time) {
    RTC_DateTypeDef DATA_INIT;
    RTC_TimeTypeDef TIME_INIT;
    RTC_GetTime(RTC_Format_BIN, &TIME_INIT);
    RTC_GetDate(RTC_Format_BIN, &DATA_INIT);

    time->year = DATA_INIT.RTC_Year + 2000;
    time->month = DATA_INIT.RTC_Month;
    time->day = DATA_INIT.RTC_Date;
    time->weekday = DATA_INIT.RTC_WeekDay;
    time->hour = TIME_INIT.RTC_Hours;
    time->minute = TIME_INIT.RTC_Minutes;
    time->second = TIME_INIT.RTC_Seconds;
    time->hour = TIME_INIT.RTC_Hours;
}
void RTCBase_SetAlarm(const RTC_DataTime_t* alarm, uint8_t mode) {
    PWR_BackupAccessCmd(ENABLE);                          // 使能备份域访问
    RTC_WaitForSynchro();                                 // 等待RTC就绪
    RTC_AlarmCmd(RTC_Alarm_A, DISABLE);                   // 关闭闹钟
    while (RTC_GetFlagStatus(RTC_FLAG_ALRAWF) == RESET);  // 等待闹钟标志位清除
    RTC_AlarmTypeDef AL_INIT;
    if (mode == MATCH_DAY) {
        AL_INIT.RTC_AlarmDateWeekDaySel =
            RTC_AlarmDateWeekDaySel_Date;           // 设置按照日期启动
        AL_INIT.RTC_AlarmDateWeekDay = alarm->day;  // 设置这个启动日期
    } else {
        AL_INIT.RTC_AlarmDateWeekDaySel =
            RTC_AlarmDateWeekDaySel_WeekDay;            // 按照星期启动
        AL_INIT.RTC_AlarmDateWeekDay = alarm->weekday;  // 设置这个启动日期
    }
    AL_INIT.RTC_AlarmTime.RTC_Hours = alarm->hour;      // 设置这个小时
    AL_INIT.RTC_AlarmTime.RTC_Minutes = alarm->minute;  // 设置这个分钟
    AL_INIT.RTC_AlarmTime.RTC_Seconds = alarm->second;  // 设置这个秒
    if (alarm->hour < 12) {
        AL_INIT.RTC_AlarmTime.RTC_H12 = RTC_H12_AM;  // 设置上午时间
    } else {
        AL_INIT.RTC_AlarmTime.RTC_H12 = RTC_H12_PM;  // 设置下午时间
    }
    AL_INIT.RTC_AlarmMask = RTC_AlarmMask_None;  // 设置闹钟掩码
    RTC_ClearFlag(RTC_FLAG_ALRAF);               // 清除闹钟标志位
    EXTI_ClearITPendingBit(EXTI_Line17);         // 清除RTC中断标志位17
    RTC_ITConfig(RTC_IT_ALRA, ENABLE);           // 使能闹钟中断
    RTC_AlarmCmd(RTC_Alarm_A, ENABLE);           // 使能闹钟
    RTC_SetAlarm(RTC_Format_BIN, RTC_Alarm_A, &AL_INIT);
}
void RTCBase_CloseAlarm(void) {
    PWR_BackupAccessCmd(ENABLE);                          // 使能备份域访问
    RTC_WaitForSynchro();                                 // 等待RTC就绪
    RTC_AlarmCmd(RTC_Alarm_A, DISABLE);                   // 关闭闹钟
    while (RTC_GetFlagStatus(RTC_FLAG_ALRAWF) == RESET);  // 等待闹钟标志位清除
    RTC_ClearFlag(RTC_FLAG_ALRAF);                        // 清除闹钟标志位
    EXTI_ClearITPendingBit(EXTI_Line17);                  // 清除RTC中断标志位17
}
