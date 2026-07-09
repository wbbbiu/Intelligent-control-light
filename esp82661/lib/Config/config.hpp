#ifndef CONGIG_HPP
#define CONGIG_HPP
#include <Arduino.h>
#define WIFI_CON_TIMEOUT 10000
#define MQTT_CON_TIMEOUT 10000
#define MQTT_SUB_TIMEOUT 60000
#define PUBLISH_TYPE 7

#define CLIENT_ID "temperature_humidity_sensor"  // 设备名
#define USER_NAME "GR1rw9sD4R"                   // 产品
#define NEED_SUBSCRIBE 2
#define SUBSCRIBE_TYPE 7
#define SER_REPLY_TYPE 6  // 服务回复类型
#define PASSWORD                                                            \
    "version=2018-10-31&res=products%2FGR1rw9sD4R%2Fdevices%2Ftemperature_" \
    "humidity_sensor&et=4146009396&method=sha1&sign="                       \
    "eb5N9WirFdG8DqeaUnPn1CX9PVg%3D"
extern const char* mqtt_sub_topic_type[NEED_SUBSCRIBE];
extern const char* mqtt_sub_topics[SUBSCRIBE_TYPE];
extern const char* mqtt_pub_topics[PUBLISH_TYPE];
extern const char* mqtt_ser_reply_topics[SER_REPLY_TYPE];
// mqtt网络接受环形缓冲区设置
#define REPLAY_RING_SIZE 1024  // mqtt网络接受的环形缓冲区大小
#define DATA_SIZE 512          // mqtt数据帧缓冲区大小
#define PAYLOAD_SIZE 2048      // mqtt数据帧最大负载大小
#define TOPIC_SIZE 128         // mqtt主题最大长度
#define MQTT_TX_BUF_SIZE 4096  // mqtt发送缓冲区大小

// iot串口接收缓冲区设置
#define IOT_RX_BUF_SIZE 8192  // 串口缓冲区接收大小
#define IOT_FRAME_MAX 2048    // 串口数据帧大小
#define TX_BUFSIZE 2048       // 串口发送帧数据大小

// 设备配置各个设备的id
typedef enum Device_Id {
    STM32,      // 设备stm32
    BLUETOOTH,  // 蓝牙设备
    WIFI,       // wifi设备
    VOICE       // 语音设备
} Device_Id;
// ESP转发给stm32的指令类型



// 需要订阅的这个主题
enum SUB_LEVEL { SUB_LEVEL_PROPERTY = 0, SUB_LEVEL_CALENDAR, SUB_LEVEL_TEMP };
enum Publish_Type { PUBLISH_POST = 0, PUBLISH_CLOUD };


// ESP转发给stm32的指令类型 ES 代表从esp到stm32的指令类型
typedef enum ESP_CMD {
    ES_WIFI_CON = 1,
    ES_SET,           // 云端属性设置
    ES_MSG_TIME,      // 云端时间校验
    ES_MSG_CALENDAR,  // 云端消息
    ES_MSG_TEMP,      // 系统指令
    ES_ADD_ALARM,     // 添加闹钟
    ES_DEL_ALARM,     // 删除闹钟
    ES_MOD_ALARM      // 修改闹钟
} ESP_CMD;

// ESP收到的消息类型  SE 代表从stm32到esp的消息类型
enum Recv_Type {
    SE_NONE,  // 当前esp没收到命令

    SE_START,  // 开机
    SE_STOP,   // 关机

    SE_QUERY_TIME,  // 查询时间
    SE_QUERY_TEMP,      // 查询天气
    SE_QUERY_CALENDAR,  // 查询日历
    SE_PROPERTY_POST,         // 属性上报命令


    SE_PROPERTY_RECV_REPLY,   // 属性设置回复命令
    // 时间校验服务回应命令
    SE_TIME_QUERY_REPLY,
    // 日历查询服务回应命令
    SE_CALENDAR_QUERY_REPLY,
    // 天气查询服务回应命令
    SE_TEMP_QUERY_REPLY,

    // 闹钟添加服务回应命令
    SE_ALARM_ADD_REPLY,
    // 闹钟删除服务回应命令
    SE_ALARM_DEL_REPLY,
    // 闹钟修改服务回应命令
    SE_ALARM_MOD_REPLY
};
#define SER_REPLY_START RECV_TIME_QUERY_REPLY
#define SER_REPLY_END RECV_ALARM_MOD_REPLY
// ESP运行时错误状态
typedef enum {
    ESP_ERR_NONE = 0,           // 无错误
    ESP_ERR_WIFI_TIMEOUT,       // wifi连接超时
    ESP_ERR_WIFI_NO_SSID,       // wifi没有ssid
    ESP_ERR_WIFI_PASS_WRONG,    // wifi密码错误
    ESP_ERR_MQTT_TCP_FAIL,      // mqtt连接失败
    ESP_ERR_MQTT_AUTH_FAIL,     // mqtt认证失败
    ESP_ERR_SUBSCRIBE_TIMEOUT,  // mqtt订阅超时
    ESP_ERR_MQTT_SUB_FAIL,      // mqtt订阅失败
    ESP_ERR_MQTT_TIMEOUT,       // mqtt连接超时
    ESP_ERR_CMD_NOT_ALLOWED,    // 该命令不合理
    ESP_ERR_JSON_PARSE,         // json解析失败
    ESP_ERR_MAX
} Esp_Error_t;

#endif