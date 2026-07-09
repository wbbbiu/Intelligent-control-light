#include "RTC_Func.h"

#include <stdlib.h>

#include "RTC_Calendar.h"
#include "RTC_Config.h"
#include "RTC_Heap.h"
#include "StorageModule.h"
#include "string.h"
#include "use.h"
Gpio_Base alarm_gpio = {ALARM_GPIO, ALARM_PIN};
//--------------------------------宏定义部分--------------------------------
void alarm_system_trigger(void* data) { Event_Push(ALARM_SYSTEM_EVENT, NULL); }

#define NEXT_NULL 0XFF  // 空指针值

//--------------------------------宏定义部分--------------------------------

//--------------------------------全局变量部分--------------------------------

RTC_Alarm_t alarm_slots = {0};
RTC_DataTime_t now_time = {0};
RTC_DataTime_t last_alarm_time = {0};

//--------------------------------全局变量部分--------------------------------

//================================函数声明================================
static void Alarm_Jump_Valid(AlarmRule_t* alarm);
void RTCFunc_CloseAlarm();
//==========================================================================
//                              链表操作函数
//==========================================================================
// 初始化空闲链表
static inline void Slot_Freelist_Init() {
    alarm_slots.free_head = 0;
    for (int i = 0; i < RTC_ALARM_MAX_COUNT; i++) {
        alarm_slots.slots[i].next = i + 1;
    }
    alarm_slots.slots[RTC_ALARM_MAX_COUNT - 1].next = NEXT_NULL;
    alarm_slots.count = 0;
}

// 空闲链表中找出这个空闲的闹钟槽
static inline uint8_t Slot_Freelist_Alloc() {
    if (alarm_slots.free_head == NEXT_NULL) {
        return NEXT_NULL;
    }
    uint8_t ret = alarm_slots.free_head;
    alarm_slots.free_head = alarm_slots.slots[ret].next;
    alarm_slots.slots[ret].next = NEXT_NULL;
    alarm_slots.count++;
    return ret;
}

// 将闹钟槽放回空闲链表
static inline uint8_t Slot_Freelist_Free(uint8_t slot) {
    if (!(alarm_slots.slots[slot].alarm_flag & ALARM_FLAG_USED)) {
        return 2;  // 防止重复 free
    }
    alarm_slots.slots[slot].next = alarm_slots.free_head;
    alarm_slots.free_head = slot;
    if (alarm_slots.count > 0) {
        alarm_slots.count--;
    }
    return 0;
}

//==========================================================================
//                              转换函数
//==========================================================================

// base时间转换为闹钟时间
static inline void AlarmRule_To_DataTime(AlarmRule_t* alarm,
                                         RTC_DataTime_t* time) {
    time->year = alarm->year;
    time->month = alarm->month;
    time->day = alarm->day;
    time->hour = alarm->hour;
    time->minute = alarm->minute;
    time->second = alarm->second;
    // 此处虽然我这个星期是不对的但是我们闹钟统一使用日期不在关心星期
    time->weekday = alarm->week;
}

// 把闹钟rule放入到这个slot中
static inline int Rule_To_Slot(AlarmRule_t* alarm) {
    // 先从空闲链表中找出一个空闲的闹钟槽
    uint8_t ret = Slot_Freelist_Alloc();
    if (ret == NEXT_NULL) {
        return -1;
    }
    // ID从1开始,0是系统闹钟的id
    if (alarm_slots.next_alarm_id == SYS_ALARM_ID) {
        alarm_slots.next_alarm_id = 1;
    }
    alarm_slots.slots[ret].alarm_id = alarm_slots.next_alarm_id++;
    alarm_slots.slots[ret].next = NEXT_NULL;
    alarm_slots.slots[ret].rule = *alarm;
    alarm_slots.slots[ret].alarm_flag |= ALARM_FLAG_USED;
    alarm_slots.slots[ret].version++;
    return ret;
}

static inline int Slot_To_Priority_t(uint8_t slot, AlarmPriority_t* priority) {
    if (slot == NEXT_NULL) {
        return -1;
    }
    AlarmSlot_t* alarm_slot = &alarm_slots.slots[slot];
    priority->slot = slot;
    priority->alarm_id = alarm_slot->alarm_id;
    priority->version = alarm_slot->version;
    priority->fire_ts = CacuclateFireTs(&alarm_slot->rule, &now_time);
    return 1;
}

//==========================================================================
//                              初始化函数
//==========================================================================

// 初始化系统闹钟,每月1号0:00触发,因为闹钟不能跨越设置
static inline uint8_t SysAlarm_Init() {
    alarm_slots.sys_alarm.type = ALARM_MONTHLY;
    // 每月1号0:00触发
    RTCBase_GetTime(&now_time);
    // 设置系统闹钟的时间为当前时间的下一个月的1号0:00
    alarm_slots.sys_alarm.month = now_time.month + 1;
    alarm_slots.sys_alarm.year = now_time.year;
    if (alarm_slots.sys_alarm.month > 12) {
        alarm_slots.sys_alarm.month = 1;
        alarm_slots.sys_alarm.year++;
    }
    alarm_slots.sys_alarm.day = 1;
    alarm_slots.sys_alarm.hour = 0;
    alarm_slots.sys_alarm.minute = 0;
    alarm_slots.sys_alarm.second = 0;
    AlarmPriority_t sys_prority;
    memset(&sys_prority, 0, sizeof(AlarmPriority_t));
    sys_prority.slot = NEXT_NULL;
    sys_prority.alarm_id = SYS_ALARM_ID;
    sys_prority.version = 1;
    sys_prority.fire_ts =
        SysAlarm_CacuclateFireTs(&alarm_slots.sys_alarm, &now_time);

    Rtc_Heap_Push(&sys_prority);
    return 0;
}
void Alarm_OFF() {
    GPIO_ResetBits(alarm_gpio.port, alarm_gpio.pin);
    RTCFunc_CloseAlarm();
}
void Alarm_ON(void* data) { GPIO_SetBits(alarm_gpio.port, alarm_gpio.pin); }
// 闹钟初始化
void RTCFunc_Alarm_Init(RTC_DataTime_t* time) {
    alarm_gpio.port = ALARM_GPIO;
    alarm_gpio.pin = ALARM_PIN;
    GPIO_Out_Init(&alarm_gpio, 0);
    RTCBase_Init(time);
    if (config_version_map[STORAGE_ID_ALARM_DATA] == 0) {
        memset(&alarm_slots, 0, sizeof(RTC_Alarm_t));
        memset(&alarm_heap, 0, sizeof(alarm_heap));
        Slot_Freelist_Init();
    }
    print_str(0, 13, "Alarm_Init");
    print_int(0, 14, alarm_slots.count);
}
void RTCFunc_Enable() {
    char buf[32];
    RTCBase_GetTime(&now_time);
    SysAlarm_Init();
    print_str(0, 5, "SysAlarm :");
    sprintf(buf, "enable %d-%d-%d:%d:%d:%d", alarm_slots.sys_alarm.year,
            alarm_slots.sys_alarm.month, alarm_slots.sys_alarm.day,
            alarm_slots.sys_alarm.hour, alarm_slots.sys_alarm.minute,
            alarm_slots.sys_alarm.second);
    print_str(0, 6, buf);
    uint8_t is_free[RTC_ALARM_MAX_COUNT] = {0};
    uint8_t p = alarm_slots.free_head;
    uint8_t safe_count = 0;
    // 1. 遍历 free list，防止死循环和越界
    while (p != NEXT_NULL && p < RTC_ALARM_MAX_COUNT &&
           safe_count < RTC_ALARM_MAX_COUNT) {
        if (is_free[p]) {
            break;  // free list 成环
        }
        is_free[p] = 1;
        p = alarm_slots.slots[p].next;
        safe_count++;
    }
    // 2. 重建 count
    alarm_slots.count = 0;
    for (int i = 0; i < RTC_ALARM_MAX_COUNT; i++) {
        AlarmRule_t* alarm = &alarm_slots.slots[i].rule;
        Alarm_Jump_Valid(alarm);
        // 无效的删除闹钟,直接跳过
        if (!(alarm_slots.slots[i].alarm_flag & ALARM_FLAG_USED) ||
            is_free[i]) {
            continue;
        }
        alarm_slots.count++;
        // 有效闹钟,检查是否需要入堆
        if (alarm->month == now_time.month || alarm->type == ALARM_WEEKLY) {
            uint32_t ts = CacuclateFireTs(
                alarm, &now_time);  // 计算出下一次执行事件当做优先级
            // 优先级异常一般是闹钟时间在当前时间之后可能是周期性闹钟等待下一个周期,不用入堆
            if (ts == MAX_PRIORITY) {
                // 如果是一次性闹钟,那么直接删除
                if (alarm->type == ALARM_ONCE) {
                    alarm_slots.slots[i].alarm_flag &=
                        ~(ALARM_FLAG_ENABLE | ALARM_FLAG_USED);
                    Slot_Freelist_Free(i);
                } else {  // 如果是周期性闹钟,那么标记为未入堆
                    alarm_slots.slots[i].alarm_flag &= ~(ALARM_FLAG_PUSHED);
                    alarm_slots.slots[i].alarm_flag |= ALARM_FLAG_USED;
                }
            } else {
                AlarmPriority_t priority;
                Slot_To_Priority_t(i, &priority);
                Rtc_Heap_Push(&priority);
                alarm_slots.slots[i].alarm_flag |= ALARM_FLAG_PUSHED;
            }
        }
    }

    RTCFunc_SetLast_Alarm();
}

//==========================================================================
//                              有效检查函数
//==========================================================================

void Pick_Valid_Alarm() {
    int j = 0;
    for (int i = 0; i < alarm_heap.count; i++) {
        // id为0是系统闹钟直接保留
        if (alarm_heap.priorities[i].alarm_id == SYS_ALARM_ID) {
            alarm_heap.priorities[j++] = alarm_heap.priorities[i];
            continue;
        }
        int slot = alarm_heap.priorities[i].slot;
        // 版本不对是错误的略过
        if (alarm_slots.slots[slot].version !=
            alarm_heap.priorities[i].version) {
            continue;
        }
        // 没使用了略过
        if (!(alarm_slots.slots[slot].alarm_flag & ALARM_FLAG_USED)) {
            continue;
        }
        if (!(alarm_slots.slots[slot].alarm_flag & ALARM_FLAG_ENABLE)) {
            continue;
        }
        // id不对是错误的略过
        if (alarm_slots.slots[slot].alarm_id !=
            alarm_heap.priorities[i].alarm_id) {
            continue;
        }
        // 如果id,版本,可用性都没问题保留
        alarm_heap.priorities[j++] = alarm_heap.priorities[i];
    }
    alarm_heap.count = j;
}

static inline int Push_Check() {
    if (alarm_heap.count >= HEAP_MAX_SIZE) {
        // 先挑选出有效部分闹钟
        Pick_Valid_Alarm();
        RTC_Heap_build();
        if (alarm_heap.count >= HEAP_MAX_SIZE) {
            return 0;
        }
    }
    return 1;
}

// 闹钟可能存在这个是小于当前时间我们需要调整一下
static void Alarm_Jump_Valid(AlarmRule_t* alarm) {
    RTCBase_GetTime(&now_time);
    if ((Compare_Now(alarm) < 0) && (alarm->type != ALARM_WEEKLY)) {
        if (alarm->type == ALARM_DAILY) {
            Next_Day(alarm);
        }
        if (alarm->type == ALARM_MONTHLY) {
            Next_Month(alarm);
        }
        if (alarm->type == ALARM_YEARLY) {
            Next_Year(alarm);
        }
    }
}

//================================静态函数部分================================

//================================公开函数部分================================

//==========================================================================
//                              闹钟增删改操作
//==========================================================================
uint8_t alarm_count = 0;
// 插入一个新的闹钟我们先和当前时间比较如果试试小了我们需要得到他真正运行时间
int RTCFunc_Alarm_Insert(AlarmRule_t* alarm) {
    print_str(0, 2, "alarm insert:");
    if (alarm_slots.count >= RTC_ALARM_MAX_COUNT) {
        print_str(0, 6, "alarm slots full\n");
        print_int(0, 7, alarm_slots.count);
        return -1;
    }

    // 如果这个闹钟比当前时间小那么久需要条道下一个可以执行的时间
    Alarm_Jump_Valid(alarm);
    int ret = Rule_To_Slot(alarm);  // 将这个闹钟放入槽
    if (ret < 0) {
        print_str(0, 6, "alarm insert failed\n");
        return -1;
    }
    // 设置闹钟的启用和有效标志
    alarm_slots.slots[ret].alarm_flag = (ALARM_FLAG_ENABLE | ALARM_FLAG_USED);
    // 如果这个闹钟是按星期的或者是本月的就考虑激活计算时间戳
    if (alarm->month == now_time.month || alarm->type == ALARM_WEEKLY) {
        print_str(0, 6, "alarm calculate");
        uint32_t ts = CacuclateFireTs(
            alarm, &now_time);  // 计算出下一次执行事件当做优先级
        // 优先级异常一般是闹钟时间在当前时间之后可能是周期性闹钟等待下一个周期,不用入堆
        if (ts == MAX_PRIORITY) {
            print_str(0, 13, "alarm priority error\n");
            // 如果是一次性闹钟,那么直接删除
            if (alarm->type == ALARM_ONCE) {
                alarm_slots.slots[ret].alarm_flag &=
                    ~(ALARM_FLAG_ENABLE | ALARM_FLAG_USED);
                Slot_Freelist_Free(ret);
            } else {  // 如果是周期性闹钟,那么标记为未入堆
                alarm_slots.slots[ret].alarm_flag &= ~(ALARM_FLAG_PUSHED);
                alarm_slots.slots[ret].alarm_flag |= ALARM_FLAG_USED;
            }
            return ret;
        }
        AlarmPriority_t priority;
        Slot_To_Priority_t(ret, &priority);
        if (!Push_Check()) {
            return ret;
        }
        Rtc_Heap_Push(&priority);  // 提供这个优先级和元素下标插入
        print_str(0, 6, "alarm push success");
        alarm_slots.slots[ret].alarm_flag |= ALARM_FLAG_PUSHED;
        // 有新的这个闹钟可能需要替换,所以查看一下是否需要替换
        RTCFunc_SetLast_Alarm();
    }
    return ret;
}

uint8_t RTCFunc_Alarm_Delete(uint8_t alarm_slot) {
    if (alarm_slot == 0xff) {
        return 0;
    }
    AlarmSlot_t* slot = &alarm_slots.slots[alarm_slot];
    AlarmPriority_t top;
    if (RTC_Heap_Top(&top) < 0) {
        return 0;
    }
    // 如果你删除的是堆顶的这个闹钟,那么你不能直接删,因为已经设置你需要替换或者关闭它
    if (top.alarm_id == slot->alarm_id && top.version == slot->version &&
        (slot->alarm_flag & ALARM_FLAG_USED)) {
        AlarmPriority_t top;
        int pop_slot = Rtc_Heap_Pop(&top);
        if (top.alarm_id != SYS_ALARM_ID) {
            // 设置这个弹出标志的时候可能这个槽已经有新闹钟了所以检查一下没有新闹钟,那么就标记为未入堆
            if (alarm_slots.slots[pop_slot].alarm_id == top.alarm_id &&
                alarm_slots.slots[pop_slot].version == top.version) {
                alarm_slots.slots[pop_slot].alarm_flag &= ~ALARM_FLAG_PUSHED;
            }
            slot->alarm_flag = 0;
            int ret = RTCFunc_SetLast_Alarm();
            // 如果没有替换只好关闭了
            if (ret == 0) {
                RTCBase_CloseAlarm();
            }
            slot->version++;
            Slot_Freelist_Free(alarm_slot);
            return 0;
        }
        if (!(slot->alarm_flag & ALARM_FLAG_USED)) {
            return 0;
        }

        slot->version++;
        Slot_Freelist_Free(alarm_slot);
        slot->alarm_flag = 0;
        return 1;
    }
    return 0;
}

// 这个地方因为顺序变化,所以我们要重新设置闹钟,当然归还id,那么设置的id就-1
uint32_t RTCFunc_Alarm_Modify(uint8_t alarm_slot, AlarmRule_t* alarm) {
    RTCBase_GetTime(&now_time);
    if (alarm_slot == 0xff) {
        return alarm_slot;
    }
    CacuclateFireTs(alarm, &now_time);  // 计算出下一次执行事件当做优先级
    AlarmSlot_t* slot = &alarm_slots.slots[alarm_slot];
    slot->rule = *alarm;
    slot->version++;
    if (alarm->month == now_time.month || alarm->type == ALARM_WEEKLY) {
        uint32_t ts = CacuclateFireTs(
            alarm, &now_time);  // 计算出下一次执行事件当做优先级
        // 优先级异常一般是闹钟时间在当前时间之后可能是周期性闹钟等待下一个周期,不用入堆
        if (ts == MAX_PRIORITY) {
            // 如果是一次性闹钟,那么直接删除
            if (alarm->type == ALARM_ONCE) {
                Slot_Freelist_Free(alarm_slot);
                alarm_slots.slots[alarm_slot].alarm_flag &=
                    ~(ALARM_FLAG_ENABLE | ALARM_FLAG_USED);
            } else {  // 如果是周期性闹钟,那么标记为未入堆
                alarm_slots.slots[alarm_slot].alarm_flag &=
                    ~(ALARM_FLAG_PUSHED);
            }
        } else {
            alarm_slots.slots[alarm_slot].alarm_flag |= ALARM_FLAG_USED;
        }
        AlarmPriority_t priority;
        Slot_To_Priority_t(alarm_slot, &priority);
        if (!Push_Check()) {
            return alarm_slot;
        }
        Rtc_Heap_Push(&priority);  // 提供这个优先级和元素下标插入
        alarm_slots.slots[alarm_slot].alarm_flag |= ALARM_FLAG_PUSHED;
        // 有新的这个闹钟可能需要替换,所以查看一下是否需要替换
        RTCFunc_SetLast_Alarm();
    }
    return alarm_slot;
}

//==========================================================================
//                              闹钟调度操作
//==========================================================================
void RTC_Load_Failed() {
    memset(&alarm_slots, 0, sizeof(alarm_slots));
    memset(&alarm_heap, 0, sizeof(alarm_heap));
    Slot_Freelist_Init();
}
// 设置距离当前时间最近的一个闹钟,如果没有返回0
int RTCFunc_SetLast_Alarm() {
    AlarmRule_t* alarm_rules;
    // 堆中存在闹钟,那么就设置距离当前时间最近的一个闹钟,如果没有返回0
    while (alarm_heap.count) {
        AlarmPriority_t top;
        if (RTC_Heap_Top(&top) < 0) {
            break;
        }
        // 系统闹钟不用判断其他的默认有效直接执行
        if (top.alarm_id == SYS_ALARM_ID) {
            alarm_rules = &alarm_slots.sys_alarm;
            AlarmRule_To_DataTime(alarm_rules, &last_alarm_time);
            RTC_Nvic_Register(alarm_system_trigger, NULL);
            RTCBase_SetAlarm(&last_alarm_time, MATCH_DAY);
            return 0;
        }
        // 其他的闹钟就需要经过版本,id,有效性判断确定有效
        uint8_t slot = top.slot;
        // 确定是当前最新版本的闹钟,并且是有效的,并且id是堆顶的闹钟的id
        if (alarm_slots.slots[slot].version != top.version) {
            AlarmPriority_t top;
            int pop_slot = Rtc_Heap_Pop(&top);
            if (top.alarm_id != SYS_ALARM_ID) {
                // 设置这个弹出标志的时候可能这个槽已经有新闹钟了所以检查一下没有新闹钟,那么就标记为未入堆
                if (alarm_slots.slots[pop_slot].alarm_id == top.alarm_id &&
                    alarm_slots.slots[pop_slot].version == top.version) {
                    alarm_slots.slots[pop_slot].alarm_flag &=
                        ~ALARM_FLAG_PUSHED;
                }
            }
            continue;
        }
        if (!(alarm_slots.slots[slot].alarm_flag & ALARM_FLAG_USED)) {
            AlarmPriority_t top;
            int pop_slot = Rtc_Heap_Pop(&top);
            if (top.alarm_id != SYS_ALARM_ID) {
                // 设置这个弹出标志的时候可能这个槽已经有新闹钟了所以检查一下没有新闹钟,那么就标记为未入堆
                if (alarm_slots.slots[pop_slot].alarm_id == top.alarm_id &&
                    alarm_slots.slots[pop_slot].version == top.version) {
                    alarm_slots.slots[pop_slot].alarm_flag &=
                        ~ALARM_FLAG_PUSHED;
                }
            }
            continue;
        }
        if (alarm_slots.slots[slot].alarm_id != top.alarm_id) {
            AlarmPriority_t top;
            int pop_slot = Rtc_Heap_Pop(&top);
            if (top.alarm_id != SYS_ALARM_ID) {
                // 设置这个弹出标志的时候可能这个槽已经有新闹钟了所以检查一下没有新闹钟,那么就标记为未入堆
                if (alarm_slots.slots[pop_slot].alarm_id == top.alarm_id &&
                    alarm_slots.slots[pop_slot].version == top.version) {
                    alarm_slots.slots[pop_slot].alarm_flag &=
                        ~ALARM_FLAG_PUSHED;
                }
            }
            continue;
        }
        alarm_rules = &alarm_slots.slots[slot].rule;
        RTCBase_GetTime(&now_time);
        if (alarm_slots.slots[slot].alarm_flag & ALARM_FLAG_ENABLE) {
            AlarmRule_To_DataTime(alarm_rules, &last_alarm_time);
            if (alarm_rules->type == ALARM_WEEKLY)
                RTCBase_SetAlarm(&last_alarm_time, MATCH_WEEK);
            else
                RTCBase_SetAlarm(&last_alarm_time, MATCH_DAY);
            RTC_Nvic_Register(Alarm_ON, NULL);
            char buf[32];
            sprintf(buf, "%d-%d %d:%d:%d", alarm_rules->month, alarm_rules->day,
                    alarm_rules->hour, alarm_rules->minute,
                    alarm_rules->second);
            print_str(0, 3, "Last_Alarm");
            print_str(0, 4, buf);
            return 1;
        }
    }
    return 0;
}

//==========================================================================
//                              闹钟关闭与系统任务
//==========================================================================

void RTCFunc_CloseAlarm() {
    AlarmPriority_t top;
    if (RTC_Heap_Top(&top) < 0) {
        return;
    }
    uint8_t slot = top.slot;
    AlarmSlot_t alarm_slot = alarm_slots.slots[slot];
    RTCBase_CloseAlarm();
    // 根据这个闹钟类型来判断下一次加入时间是多少
    switch (alarm_slot.rule.type) {
        // 一次性闹钟,直接删除
        case ALARM_ONCE:
            RTCFunc_Alarm_Delete(slot);
            RTCFunc_SetLast_Alarm();
            return;
        case ALARM_DAILY:  // 每天执行,更改天
            Next_Day(&alarm_slot.rule);
            break;
        case ALARM_MONTHLY:  // 每月执行,更改天
            Next_Month(&alarm_slot.rule);
            break;
        case ALARM_YEARLY:  // 每年执行,更改天
            Next_Year(&alarm_slot.rule);
            break;
    }
    RTCFunc_Alarm_Modify(slot, &alarm_slot.rule);
    RTCFunc_SetLast_Alarm();
}

void system_alarm_task() {
    RTCBase_CloseAlarm();
    Next_Month(&alarm_slots.sys_alarm);
    AlarmPriority_t sys_prority;
    sys_prority.slot = NEXT_NULL;
    sys_prority.alarm_id = SYS_ALARM_ID;
    sys_prority.version = 1;
    sys_prority.fire_ts =
        SysAlarm_CacuclateFireTs(&alarm_slots.sys_alarm, &now_time);
    Rtc_Heap_Push(&sys_prority);
    // 先挑选出有效部分闹钟
    Pick_Valid_Alarm();

    RTC_Heap_build();

    for (int i = 0; i < RTC_ALARM_MAX_COUNT; i++) {
        if (!(alarm_slots.slots[i].alarm_flag & ALARM_FLAG_USED)) continue;
        AlarmSlot_t* temp_alarm_slot = &alarm_slots.slots[i];
        // 如果这个闹钟是有效的,并且没有被处理过,那么就计算他的这个优先级,并插入到堆
        if ((temp_alarm_slot->alarm_flag & ALARM_FLAG_ENABLE) &&
            (!(temp_alarm_slot->alarm_flag & ALARM_FLAG_PUSHED))) {
            Alarm_Jump_Valid(&temp_alarm_slot->rule);
            // 如果这个闹钟是按星期的或者是本月的就考虑激活计算时间戳
            if (temp_alarm_slot->rule.month == now_time.month ||
                temp_alarm_slot->rule.type == ALARM_WEEKLY) {
                uint32_t ts = CacuclateFireTs(
                    &temp_alarm_slot->rule,
                    &now_time);  // 计算出下一次执行事件当做优先级

                if (ts == MAX_PRIORITY) {
                    temp_alarm_slot->alarm_flag &=
                        ~(ALARM_FLAG_ENABLE | ALARM_FLAG_USED);
                    Slot_Freelist_Free(i);
                    continue;
                } else {
                    temp_alarm_slot->alarm_flag |= ALARM_FLAG_USED;
                }
                AlarmPriority_t priority;
                Slot_To_Priority_t(i, &priority);
                if (!Push_Check()) {
                    continue;
                }
                Rtc_Heap_Push(&priority);  // 提供这个优先级和元素下标插入
                temp_alarm_slot->alarm_flag |= ALARM_FLAG_PUSHED;
            }
        }
    }
    RTCFunc_SetLast_Alarm();
}

//================================公开函数部分================================