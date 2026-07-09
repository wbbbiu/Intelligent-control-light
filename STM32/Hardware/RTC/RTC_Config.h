#ifndef __RTC_CONFIG_H__
#define __RTC_CONFIG_H__
#include "stm32f4xx.h"
//---------------------------------宏定义部分-------------------------------//
// 闹钟最大数目
#define RTC_ALARM_MAX_COUNT 64
// 最小堆的容量大小
#define HEAP_MAX_SIZE 128
// 闹钟有效标志位
#define ALARM_FLAG_USED (1U << 0)
// 闹钟启用标志位
#define ALARM_FLAG_ENABLE (1U << 1)
// 闹钟入堆标志位
#define ALARM_FLAG_PUSHED (1U << 2)
#define SYS_ALARM_ID 0  // 系统闹钟ID
//---------------------------------宏定义部分-------------------------------//

//---------------------------------类型定义部分-------------------------------//
// 闹钟类型
typedef enum {
    ALARM_ONCE = 0,  // 一次性闹钟
    ALARM_DAILY,     // 每天重复
    ALARM_WEEKLY,    // 每周重复
    ALARM_MONTHLY,   // 每月重复
    ALARM_YEARLY,    // 每年重复用于生日
} AlarmType_t;
// 闹钟规则
typedef struct {
    uint16_t year;
    uint8_t type;
    uint8_t month;
    uint8_t day;

    uint8_t hour;
    uint8_t minute;
    uint8_t second;

    uint8_t week_mask;
    uint8_t week;
} AlarmRule_t;
// 闹钟槽位对应信息
typedef struct {
    AlarmRule_t rule;    // 闹钟规则
    uint32_t alarm_id;   // 闹钟ID
    uint32_t version;    // 版本号
    uint8_t next;        // 下一个闹钟槽位
    uint8_t alarm_flag;  // 是否被使用
} AlarmSlot_t;

typedef struct {
    AlarmSlot_t slots[RTC_ALARM_MAX_COUNT];
    uint32_t next_alarm_id;  // 下一个闹钟ID
    AlarmRule_t sys_alarm;   // 系统闹钟
    uint8_t count;           // 闹钟数量
    uint8_t free_head;       // 空闲头指针
} RTC_Alarm_t;

// 闹钟优先级
typedef struct {
    uint8_t slot;       // 闹钟槽位
    uint32_t alarm_id;  // 闹钟ID
    uint32_t version;   // 版本号
    uint32_t fire_ts;   // 触发时间戳
} AlarmPriority_t;
typedef struct {
    AlarmPriority_t priorities[HEAP_MAX_SIZE];
    uint8_t count;  // 闹钟优先级数量
} RTC_AlarmPriority_t;
#endif