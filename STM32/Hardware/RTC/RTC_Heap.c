#include "RTC_Heap.h"

#include "RTC_Calendar.h"

RTC_AlarmPriority_t alarm_heap = {0};
// 挑选heap中有效部分
//==========================================================================
//                              优先级计算函数
//==========================================================================

// 按照星期的闹钟优先级计算
static inline uint32_t get_weekly_alarm_priority(AlarmRule_t* alarm,
                                                 RTC_DataTime_t* now_time) {
    uint32_t fire_ts = 0, now_ts = 0;
    for (int i = now_time->weekday, j = 0; j < 7; j++) {  // 遍历一个星期
        if ((alarm->week_mask & (1 << i)) !=
            0) {  // 如果某个星期能触发,此时是最近的星期我们按照这个计算
            fire_ts = alarm->hour * 60 * 60 + alarm->minute * 60 +
                      alarm->second;  // 只计算时分秒,天的差数就是j
            now_ts = now_time->hour * 60 * 60 + now_time->minute * 60 +
                     now_time->second;  // 当前时间的时间戳
            if (j == 0 && fire_ts < now_ts) {
                i = i >= 7 ? 1 : i + 1;
                continue;
            }
            alarm->week = i;  // week_mask是星期掩码这个才是具体哪个星期
            return fire_ts + j * 24UL * 3600UL - now_ts;  // 补上相差天数
            break;
        }
        // 如果i大于等于7,则i=1,否则i=i+1,实现星期的循环
        i = i >= 7 ? 1 : i + 1;
    }
    return MAX_PRIORITY;
}

// 按照日期的闹钟优先级计算
static inline uint32_t get_daily_alarm_priority(AlarmRule_t* alarm,
                                                RTC_DataTime_t* now_time) {
    uint32_t fire_ts = 0, now_ts = 0;
    fire_ts = alarm->day * 24 * 60 * 60 + alarm->hour * 60 * 60 +
              alarm->minute * 60 + alarm->second;
    now_ts = now_time->day * 24 * 60 * 60 + now_time->hour * 60 * 60 +
             now_time->minute * 60 + now_time->second;
    // 如果时间戳小说明是明天触发加一天事件
    if (fire_ts < now_ts) {
        return MAX_PRIORITY;
    }
    return fire_ts - now_ts;
}

// 计算这个事件戳并得出优先级
uint32_t CacuclateFireTs(AlarmRule_t* alarm, RTC_DataTime_t* now_time) {
    // 闹钟的时间戳,当前时间的时间戳
    if (alarm->type == ALARM_WEEKLY) {  // 如果按照星期启用
        return get_weekly_alarm_priority(alarm, now_time);
    } else {
        return get_daily_alarm_priority(alarm, now_time);
    }
}
uint32_t SysAlarm_CacuclateFireTs(AlarmRule_t* alarm,
                                  RTC_DataTime_t* now_time) {
    uint32_t fire_ts = 0, now_ts = 0;
    // 本月最后一天的24:60:60加上1s
    fire_ts =
        Calendar_GetMonthDays(now_time->year, now_time->month) * 24 * 60 * 60;
    now_ts = now_time->day * 24 * 60 * 60 + now_time->hour * 60 * 60 +
             now_time->minute * 60 + now_time->second;
    // 如果时间戳小说明是明天触发加一天事件
    if (fire_ts < now_ts) {
        return MAX_PRIORITY;
    }
    return fire_ts - now_ts;
}
void RTC_Heap_build() {
    if (alarm_heap.count <= 1) {
        return;
    }
    // 重新进行这个最小堆的调整
    for (int i = (alarm_heap.count - 2) / 2; i >= 0; i--) {
        int j = i;
        int swap_index;

        while (j < alarm_heap.count) {
            swap_index = -1;
            int left_index = j * 2 + 1, right_index = j * 2 + 2;
            if (right_index < alarm_heap.count) {
                swap_index = alarm_heap.priorities[left_index].fire_ts <
                                     alarm_heap.priorities[right_index].fire_ts
                                 ? left_index
                                 : right_index;
            } else if (left_index < alarm_heap.count) {
                swap_index = left_index;
            }
            if (swap_index == -1) {
                break;
            } else {
                if (alarm_heap.priorities[j].fire_ts >
                    alarm_heap.priorities[swap_index].fire_ts) {
                    AlarmPriority_Swap(&alarm_heap.priorities[j],
                                       &alarm_heap.priorities[swap_index]);
                    j = swap_index;
                } else {
                    break;
                }
            }
        }
    }
}
int Rtc_Heap_Pop(AlarmPriority_t* priority) {
    if (alarm_heap.count == 0) {
        return -1;
    }
    *priority = alarm_heap.priorities[0];
    uint8_t index = 0;
    int slot = alarm_heap.priorities[index].slot;
    alarm_heap.priorities[index] = alarm_heap.priorities[alarm_heap.count - 1];
    alarm_heap.count--;
    while (index < alarm_heap.count) {
        int swap_index = -1;
        if (index * 2 + 2 < alarm_heap.count) {
            swap_index = alarm_heap.priorities[index * 2 + 1].fire_ts <
                                 alarm_heap.priorities[index * 2 + 2].fire_ts
                             ? index * 2 + 1
                             : index * 2 + 2;
        } else if (index * 2 + 1 < alarm_heap.count) {
            swap_index = index * 2 + 1;
        }
        if (swap_index == -1) {
            break;
        } else {
            if (alarm_heap.priorities[index].fire_ts >
                alarm_heap.priorities[swap_index].fire_ts) {
                AlarmPriority_Swap(&alarm_heap.priorities[index],
                                   &alarm_heap.priorities[swap_index]);
                index = swap_index;
            } else {
                break;
            }
        }
    }
    return slot;
}
int RTC_Heap_Top(AlarmPriority_t* priority) {
    if (alarm_heap.count == 0) {
        return -1;
    }
    *priority = alarm_heap.priorities[0];
    return 0;
}
uint8_t Rtc_Heap_Push(const AlarmPriority_t* priority) {
    if (priority == NULL) {
        return 0;
    }

    if (alarm_heap.count >= HEAP_MAX_SIZE) {
        return 0;
    }

    int index = alarm_heap.count;
    alarm_heap.priorities[index] = *priority;
    // 上浮调整
    while (index > 0 && alarm_heap.priorities[index].fire_ts <
                            alarm_heap.priorities[(index - 1) / 2].fire_ts) {
        AlarmPriority_Swap(&alarm_heap.priorities[index],
                           &alarm_heap.priorities[(index - 1) / 2]);
        index = (index - 1) / 2;
    }
    alarm_heap.count++;
    return 1;
}