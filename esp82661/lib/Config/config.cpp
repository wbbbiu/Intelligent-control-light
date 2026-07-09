#include "config.hpp"

const char* mqtt_sub_topic_type[NEED_SUBSCRIBE] = {
    // // 1. 平台指令下发（设备专属）
    // "$sys/" USER_NAME"/" CLIENT_ID "/cmd/request/+",
    // 2. 云端属性修改（设备专属）
    "$sys/" USER_NAME "/" CLIENT_ID "/thing/property/set",
    // 3. 自定义云服务 用于查询日历
    "$sys/" USER_NAME "/" CLIENT_ID "/thing/service/+/invoke"};
const char* mqtt_sub_topics[SUBSCRIBE_TYPE] = {
    "$sys/" USER_NAME "/" CLIENT_ID "/thing/property/set",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/TimeVerification_Rsp/invoke",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/calendar_rsp/invoke",
    "$sys/" USER_NAME "/" CLIENT_ID "/thing/service/weather_response/invoke",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/Alarm_Add_Ser/invoke",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/Alarm_Del_Ser/invoke",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/Alarm_Dom_Ser/invoke"
};
const char* mqtt_ser_reply_topics[SER_REPLY_TYPE] = {
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/TimeVerification_Rsp/invoke_reply",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/calendar_rsp/invoke_reply",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/weather_response/invoke_reply",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/Alarm_Add_Ser/invoke_reply",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/Alarm_Del_Ser/invoke_reply",
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/service/Alarm_Dom_Ser/invoke_reply"
};
const char* mqtt_pub_topics[PUBLISH_TYPE] = {
    "$sys/" USER_NAME "/" CLIENT_ID "/thing/property/post",  // 属性上报
    "$sys/" USER_NAME "/" CLIENT_ID
    "/thing/event/post"  // 事件上报（日历/天气都用这个）
};
