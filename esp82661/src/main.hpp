#ifndef MAIN_HPP
#define MAIN_HPP
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include "IoT_Protocol.hpp"
#include "Self_Mqtt.hpp"
#include <Arduino.h>
#include "config.hpp"
const char* HOST = "mqtts.heclouds.com";
const int PORT = 1883;

enum EspState {
    ESP_IDLE=0,//待机状态
    ESP_WIFI_CONNECTING,//wifi连接中
    ESP_MQTT_CONNECTING,//mqtt连接中
    ESP_MQTT_SUBSCRIBING,//mqtt订阅中
    ESP_MQTT_ONLINE,//mqtt连接成功
    ESP_ERROR,//错误状态  
};
typedef struct ESP_Context_t{
    EspState state;//当前状态
    uint32_t err_code;//错误码
    uint32_t wifi_last_connect_time;//网络链接时间
    uint32_t mqtt_last_connect_time;//服务器链接时间
    uint32_t last_recv_time;//最后一次接收消息时间
    uint32_t mqtt_ping_time;//mqtt心跳时间
    uint32_t cur_cmd;//当前命令
    uint32_t last_show_err;//最后一次显示错误时间
    uint32_t mqtt_ready;//mqtt就绪标志
    uint8_t mqtt_subscribed_level;//mqtt订阅等级
    uint8_t sub_publish_flag;//订阅发布标志位
    uint32_t publish_pending;//是否有待转发消息
    uint8_t ring_buf[REPLAY_RING_SIZE];
    uint16_t ring_buf_head;
    uint16 ring_buf_tail;
    uint8_t mqtt_data_buf[DATA_SIZE];
}ESP_Context_t;
typedef struct Data_Info{
   uint8_t len_size;
   uint16_t payload_size;
   uint16_t frame_size;
}Data_Info;
Mqtt_Key key;
WiFiClient client;
ESP_Context_t context;
#endif