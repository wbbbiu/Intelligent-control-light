#ifndef STORAGE_MODULE_H
#define STORAGE_MODULE_H
#include "SelfError.h"
#include "flash_base.h"
#include "flash_config.h"

// 存入类型是配置还是日志
#define CONFIG_FLASH 0
#define LOG_FLASH 1
// 扇区大小
#define SECTOR_SIZE 0X1000
// 块大小
#define BLOCK_SIZE 0X10000

// 一共是两个方向这个配置的写入和这个日志写入
typedef struct Flash_Map_t {
  uint16_t log_cur;                          // 日志写位置
  uint16_t config_cur;                       // 配置写位置
  uint16_t config_addrs[STORAGE_ID_MAX + 1]; // 记录结构体映射位置
} Flash_Map_t;
/*
 * @brief flash初始化第一次使用需要
 * @param spi spi设备
 * @return 空
 **/
void Flash_Original(Spi_Device *spi);
/*
 * @brief 寻找这个空闲没写过的这个页面
 * @param spi spi设备
 * @param mode 存入类型
 * @param ret 空闲页面地址
 * @return 空
 * @note 找不到空闲页面,则返回错误码
 */
System_Error_t Flash_Find_Idle(Spi_Device *spi, uint8_t mode, uint32_t *ret);
/*
 * @brief 将这个结构体映射读取出来
 * @param spi spi设备
 * @param ret 返回空闲地址
 * @return 状态码
 */
System_Error_t Flash_Enable(Spi_Device *spi, uint32_t *ret);
/*
 * @brief 按扇区存储的情况提供这个结构体的index,然后写入配置
 * @param spi spi设备
 * @param index 结构体索引
 * @param data 数据指针
 * @param len 数据长度
 * @return 状态码
 */
System_Error_t Flash_Config_Write(Spi_Device *spi, uint16_t index,
                                  uint8_t *data, uint32_t len);
/*
 * @brief 按扇区存储的情况提供这个结构体的index 读取配置
 * @param spi spi设备
 * @param index 结构体索引
 * @param data 数据指针
 * @param len 数据长度
 * @return 状态码
 */
System_Error_t Flash_Config_Read(Spi_Device *spi, uint16_t index, uint8_t *data,
                                 uint32_t len);
/*
 * @brief 复制到这个空闲区
 * @param spi spi设备
 * @param idle 空闲页面地址
 * @param start_page 开始页面地址
 * @return 状态码
 */
System_Error_t Flash_Copy_Idle(Spi_Device *spi, uint16_t *idle,
                               uint16_t *start_page);
/*
 * @brief 配置写满回到开头
 * @param spi spi设备
 * @return 状态码
 */
System_Error_t Flash_Begin_Config(Spi_Device *spi);
/*
 * @brief 日志写满回到开头
 * @param spi spi设备
 * @return 空
 */
void Flash_Begin_Log(Spi_Device *spi);
/*
 * @brief flash写需要存储的配置结构体
 * @param spi spi设备
 * @param id 结构体索引
 * @param data 数据指针
 * @param len 数据长度
 * @param mode 存入类型 CONFIG_FLASH 存入结构体 LOG_FLASH存入日志
 * @return 状态码
 */
System_Error_t Flash_Write_Data(Spi_Device *spi, uint16_t id, uint8_t *data,
                                uint32_t len, uint8_t mode);
/*
 * @brief 读取配置
 * @param spi spi设备
 * @param id 结构体索引
 * @param data 数据指针
 * @param len 数据长度
 * @return 状态码
 */
System_Error_t Flash_Read_Config(Spi_Device *spi, uint16_t id, uint8_t *data,
                                 uint32_t len);
/*
 * @brief 读取日志
 * @param spi spi设备
 * @param data 数据指针
 * @param len 数据长度
 * @param mode 存入类型 CONFIG_FLASH 存入结构体 LOG_FLASH存入日志
 * @param count 读取条数
 * @return 状态码
 */
System_Error_t Flash_Read_LOG(Spi_Device *spi, uint8_t *data, uint32_t len,
                              uint8_t mode, uint16_t count);
extern uint32_t config_version_map[STORAGE_ID_MAX + 1];
void Flash_GC_Loop(Spi_Device *spi);
extern Flash_Map_t flash_map;
#endif