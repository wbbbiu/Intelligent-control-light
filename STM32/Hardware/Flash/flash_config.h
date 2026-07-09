#ifndef FLASH_CORE_H
#define FLASH_CORE_H
#include "stm32f4xx.h"
/*
flash的这个存储分为两个部分一个部分是存储这个结构体一部分是存储这个日志还有一部是空闲搬运
*/
#define WRITE_ENABLE 0X06    // 写使能
#define WRITE_DATA 0X02      // 写数据
#define READ_R1 0X05         // 读寄存器1
#define READ_R2 0X35         // 读寄存器2
#define READ_R3 0X15         // 读寄存器3
#define ERASE_SECTOR 0X20    // 擦除扇区
#define ERASE_BLOCK32 0X52   // 擦除block32
#define ERASE_BLOCK64 0Xd8   // 擦除block64
#define ERASE_ALL 0XC7       // 全擦除
#define WAIT_BUYS_MASK 0X01  // 忙等待掩码
#define READ_MASK 0XFF       // 只读的掩码发送全1,因为0不能变1
#define READ_DATA 0X03       // 读数据
// 系统配置页的起始地址和结束地址
#define CONFIG_START_PAGE 0
#define CONFIG_END_PAGE 0x3FFF

// 空闲搬运页的起始地址和结束地址
#define IDLE_START_PAGE 0X4000
#define IDLE_END_PAGE 0X40FF

// 日志页的起始地址和结束地址
#define LOG_START_PAGE 0x4100
#define LOG_END_PAGE 0x7FFF

// 这个配置的一些条件约束
//  城市名称的长度
#define CITY_SIZE 32
// wifi名称的长度
#define WIFI_NAME_SIZE 64
// wifi密码的长度
#define WIFI_PASSWORD_SIZE 64
#define MEM_EMPTY 0xff
#define MEM_WRITING 0X7F
#define MEM_VALID 0X6F
// 验证标识
#define MAGIC 0x5A5A
#define MAGIC_MASK 0x5A5A
// 最多多种结构体存储在日志页
#define LOG_MAX_COUNT 50

/*--------------------记录下这个结构体的id,查询还有插入的时候都使用这个id-------------------------*/
typedef enum {
    STORAGE_ID_SYS_CONFIG = 0,  // 系统配置
    STORAGE_ID_WIFI_CONFIG,     // wifi配置
    STORAGE_ID_ALARM_DATA,      // 闹钟阵列
    STORAGE_ID_MAX              // 用来统计有多少个ID
} Storage_Data_ID_e;

#pragma pack(push, 1)
// flash的头结构体
typedef struct Flash_Header_t {
    uint16_t magic;    // 一个验证标识
    uint16_t id;       // 这个页面对应的结构体
    uint32_t version;  // 当前结构体的版本
    uint16_t crc16;    // 16位校验和
    uint16_t len;      // 这个结构体长度
} Flash_Header_t;

// 系统配置结构体
typedef struct Sys_Config_t {
    // 城市
    char city[CITY_SIZE];
    // 默认颜色
    int default_color;
    // 音量
    uint8_t volume;
} Sys_Config_t;
// wifi配置结构体
typedef struct WIFI_Config {
    char wifi_name[WIFI_NAME_SIZE];
    char wifi_password[WIFI_PASSWORD_SIZE];
} WIFI_Config;
#pragma pack(pop)
extern Sys_Config_t sys_config;  // 系统配置
extern WIFI_Config wifi_config;  // wifi配置
// alarm_slots
#endif