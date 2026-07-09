#ifndef SELF_ERROR_H
#define SELF_ERROR_H
#include "stm32f4xx.h"
typedef enum {
    MOD_ADC = 1,
    MOD_PWM,
    MOD_ENV,
    MOD_FLASH,
} Module_ID_t;
typedef enum {
    PWMERR_TIM_OCCUPY,       // 定时器被占用
    PWMERR_TIM_ERR,          // TIM错误不支持TIM
    PWMERR_FREQUENCY_LOW,    // 频率过高
    PWMERR_RESOLUTION_LARGE  // 分辨率过高
} PWM_Errno_t;
typedef enum {
    ADC_TIME_OUT  // ADC获取超时
} ADC_Errno_t;
typedef enum {
    DIV_ZERO  // ADC获取超时
} ENV_Errno_t;
extern const char* Err_Str[][10];

typedef union {
    uint32_t all;
    struct {
        uint16_t errno;   // 错误编号
        uint8_t module;   // 错误模块
        uint8_t reserve;  // 保留位
    } bits;
} System_Error_t;

typedef enum {
    WDATA_LEN_LARGE,     // 写入数据长度过长
    SECTOR_INDEX_LARGE,  // 扇区下标过大
    FLASH_CONFUSION,     //
    FLASH_HEADER_ERR,
    FLASH_CRC_WAR,  // CRC警报就是当前错了但是找到替补
    FLASH_CRC_ERR,  // CRC错误当前错了找不到题目
    FLASH_NOT_FOUND
} Flash_Errno_t;
#endif