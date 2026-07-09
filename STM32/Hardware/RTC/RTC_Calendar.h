#ifndef __RTC_CALENDAR_H__
#define __RTC_CALENDAR_H__
#include "RTC_Base.h"
#include "RTC_Config.h"
extern const uint8_t days_table[12];
// 判断闰年函数
static inline uint8_t Is_Leap_Year(uint16_t year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}
// 获取月份天数函数
static uint8_t Calendar_GetMonthDays(uint16_t year, uint8_t month) {
    if (month == 2 && Is_Leap_Year(year)) {
        return 29;
    }
    return days_table[month - 1];
}
// 计算下一天的时间
static inline void Next_Day(AlarmRule_t* rule) {
    rule->day++;
    if (rule->day > Calendar_GetMonthDays(rule->year, rule->month)) {
        rule->day = 1;
        rule->month++;
    }
    if (rule->month > 12) {
        rule->month = 1;
        rule->year++;
    }
}
// 计算下一年的时间
static inline void Next_Year(AlarmRule_t* rule) { rule->year++; }
// 计算下一个月的时间
static inline void Next_Month(AlarmRule_t* rule) {
    rule->month++;
    if (rule->month > 12) {
        rule->month = 1;
        rule->year++;
    }
    while (Calendar_GetMonthDays(rule->year, rule->month) < rule->day) {
        rule->month++;
        if (rule->month > 12) {
            rule->month = 1;
            rule->year++;
        }
    }
}

#endif
