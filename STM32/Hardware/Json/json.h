#ifndef __JSON_H__
#define __JSON_H__

#include "stm32f4xx.h"

#define JSON_MAX_COUNT 15
// JSON 数据类型枚举
typedef enum DataType { TYPE_INT, TYPE_CHAR, TYPE_FLOAT } DataType;
/**
 * @brief JSON 对象结构体
 *
 * @param start JSON 字符串起始地址
 * @param len JSON 字符串长度
 * @note:
 * 这个地方json对象只是指针指向不会复制字符串内容,因此在使用时需要注意字符串的生命周期
 */
typedef struct {
    const char* start;
    uint16_t len;
} JsonObj_t;
/**
 * @brief JSON 键值对结构体,用于存储JSON对象中的键值对,支持整数、浮点数、字符串类型
 *
 * @param key 键名
 * @param type 键值类型
 * @param value 键值
 * @note:
 * 这个地方json键值对只是指针指向不会复制字符串内容,因此在使用时需要注意字符串的生命周期
 */
typedef struct Kv_t {
    const char* key;
    DataType type;
    union {
        int value_int;
        const char* value_char;
        float value_float;
    } value;
} Kv_t;
//这个json键对值的初始化每次新的json对象的这个键对值配置都要重新初始化
void Kv_Enable(void);
//添加整数键值对
void Kv_AddInt(const char* key, int value);
//添加浮点数键值对
void Kv_AddFloat(const char* key, float value);
//添加字符串键值对
void Kv_AddChar(const char* key, const char* value);
/**
 * @brief 解析JSON字符串,并提取根对象
 *
 * @param json JSON 字符串
 * @param json_len JSON 字符串长度
 * @param root 解析后的根对象指针
 * @return uint8_t 解析结果
 */
uint8_t Json_ParseRoot(const char* json, uint16_t json_len, JsonObj_t* root);
/**
 * @brief 从JSON对象中提取整数键值对
 *
 * @param obj JSON 对象
 * @param key 键名
 * @param value 提取到的整数值指针
 * @return int 成功返回1,失败返回0
 */
int JsonObj_GetInt(const JsonObj_t* obj, const char* key, int* value);
/**
 * @brief 从JSON对象中提取字符串键值对
 *
 * @param obj JSON 对象
 * @param key 键名
 * @param value 提取到的字符串值指针
 * @param len 字符串缓冲区长度
 * @return int 成功返回1,失败返回0
 */
int JsonObj_GetString(const JsonObj_t* obj, const char* key, char* value,
                      uint16_t len);
/**
 * @brief 从JSON对象中提取浮点数键值对
 *
 * @param obj JSON 对象
 * @param key 键名
 * @param value 提取到的浮点数值指针
 * @return int 成功返回1,失败返回0
 */
int JsonObj_GetFloat(const JsonObj_t* obj, const char* key, float* value);
/**
 * @brief 从JSON对象中提取对象键值对
 *
 * @param obj JSON 对象
 * @param key 键名
 * @param value 提取到的对象值指针
 * @return int 成功返回1,失败返回0
 */
int JsonObj_GetObj(const JsonObj_t* obj, const char* key, JsonObj_t* value);
/**
 * @brief 构建上传属性的这个JSON字符串,里面的键值对是通过Kv_AddInt、Kv_AddFloat、Kv_AddChar添加的
 *
 * @param json JSON 字符串指针
 * @param json_len JSON 字符串长度
 * @param id 属性ID
 * @return int 成功返回1,失败返回0
 */
int Property_Json_Build(char* json, uint16_t json_len, uint16_t id);
/**
 * @brief 构建上传事件的这个JSON字符串,里面的键值对是通过Kv_AddInt、Kv_AddFloat、Kv_AddChar添加的
 *
 * @param json JSON 字符串指针
 * @param json_len JSON 字符串长度
 * @param id 事件ID
 * @param event_name 事件名称
 * @return int 成功返回1,失败返回0
 */
int Event_Json_Build(char* json, uint16_t json_len, uint16_t id,
                     char* event_name);

#endif
