
#include "main.hpp"
#define HEAD_ERR 1
#define TAIL_ERR 1 << 1
#define IOT_BUF_SIZE 1500
uint8_t iot_pro_buf[IOT_BUF_SIZE];
// 错误对应的字符
const static char* err_str[ESP_ERR_MAX] = {
    "no error",             // 0 ESP_ERR_NONE
    "wifi timeout",         // 1 ESP_ERR_WIFI_TIMEOUT
    "wifi no ssid",         // 2 ESP_ERR_WIFI_NO_SSID
    "wifi pass wrong",      // 3 ESP_ERR_WIFI_PASS_WRONG
    "mqtt tcp fail",        // 4 ESP_ERR_MQTT_TCP_FAIL
    "mqtt auth fail",       // 5 ESP_ERR_MQTT_AUTH_FAIL
    "subscribe timeout",    // 6 ESP_ERR_SUBSCRIBE_TIMEOUT
    "mqtt subscribe fail",  // 7 ESP_ERR_MQTT_SUB_FAIL
    "mqtt timeout",         // 8 ESP_ERR_MQTT_TIMEOUT
    "cmd not allowed",      // 9 ESP_ERR_CMD_NOT_ALLOWED
    "json parse fail"       // 10 ESP_ERR_JSON_PARSE
};
uint8_t mqtt_rx_buf[1500];  // mqtt的接受缓冲区
JsonDocument doc;           // 解析json的

static inline void printHex(const uint8_t* data, int len) {
    for (int i = 0; i < len; i++) {
        Serial1.printf("%02X ", data[i]);
    }
    Serial1.println();
}

// ========== 环形缓冲区 ==========
static inline uint16 ring_index(uint16 offset) {
    return (context.ring_buf_head + offset) & (REPLAY_RING_SIZE - 1);
}

static inline uint8 ring_peek(uint16 offset) {
    return context.ring_buf[ring_index(offset)];
}

static inline uint16 ring_avaliable() {
    return (context.ring_buf_tail + REPLAY_RING_SIZE - context.ring_buf_head) &
           (REPLAY_RING_SIZE - 1);
}

static inline void ring_drop(uint16 peek) {
    context.ring_buf_head = ring_index(peek);
}

static inline void ring_inputbyte(uint8_t data) {
    uint16 next = (context.ring_buf_tail + 1) & (REPLAY_RING_SIZE - 1);
    if (next == context.ring_buf_head) {
        ring_drop(1);
    }
    context.ring_buf[context.ring_buf_tail] = data;
    context.ring_buf_tail = next;
}

// ========== MQTT 回复处理 ==========


// 心跳任务在心跳结束的前1/10的时候发送心跳
void Mqtt_Ping_Task() {
    if (context.state != ESP_MQTT_ONLINE) {
        return;
    }
    if (millis() - context.mqtt_ping_time > HEARTBEAT * 900) {
        uint8_t ping_msg[] = {0xc0, 0x00};
        client.write(ping_msg, sizeof(ping_msg));
        context.mqtt_ping_time = millis();
    }
}

// 根据当前订阅等级发布订阅报文
static inline void publish_subscription(uint8_t sub_level) {
    if (context.mqtt_subscribed_level >= NEED_SUBSCRIBE) {
        return;
    }
    Subscription_Create(&mqtt_msg, (uint8_t*)mqtt_sub_topic_type[sub_level],
                        strlen(mqtt_sub_topic_type[sub_level]));
    client.write(mqtt_msg.buf, mqtt_msg.len);
    context.sub_publish_flag = 1;
    context.last_recv_time = millis();
}

// ========== 回复码判断 ==========
uint8_t reply_conack(const char* payload, uint16_t len) {
    if (len < 4) {
        return 0xff;
    }
    if (payload[0] != 0x20) {
        Serial1.printf("not CONACK\n");
        return 0xff;
    }
    if (payload[1] != 0x02) {
        Serial1.printf("len error\n");
        return 0xff;
    }
    Serial1.printf("conack ret=%d\n", payload[3]);
    return payload[3];
}

uint8_t reply_suback(const char* payload, uint16_t len) {
    if (len < 5) {
        return 0;
    }
    if (payload[0] != 0x90) {
        Serial1.printf("not SUBACK\n");
        return 0;
    }
    Serial1.printf("suback ret=%d\n", payload[4]);
    return payload[4] == 0x00;
}

// wifi链接的返回码判断
static inline void WiFi_Con_Err_Pri(uint8_t err_code) {
    switch (err_code) {
        case WL_NO_SSID_AVAIL:
            context.err_code = ESP_ERR_WIFI_NO_SSID;
            break;
        case WL_CONNECT_FAILED:
            context.err_code = ESP_ERR_WIFI_PASS_WRONG;
            break;
        default:
            context.err_code = ESP_ERR_WIFI_TIMEOUT;
            break;
    }
}

// ========== STM32命令检查 ==========
static inline bool stm32_cmd_check(uint8_t cmd_type) {
    if (context.state == ESP_IDLE) {
        return cmd_type == SE_START || cmd_type == SE_STOP;
    }

    if (cmd_type >= 3 && cmd_type <= 12) {
        return context.state != ESP_IDLE && context.state != ESP_ERROR;
    }
    return true;
}

// ========== 状态机处理 ==========
static inline void handle_state_esp_err() {
    if (context.last_show_err != context.err_code) {
        if (context.err_code != ESP_ERR_NONE) {
            Serial1.println();
            if (context.err_code < ESP_ERR_MAX) {
                Serial1.printf("err_code=%d,err_str=%s", context.err_code,
                               err_str[context.err_code]);
            } else {
                Serial1.printf("err_code=%d,err_str=unknown", context.err_code);
            }
            context.last_show_err = context.err_code;
            context.err_code = ESP_ERR_NONE;
        }
    }
}

static inline void handle_state_wifi_con() {
    if (WiFi.status() == WL_CONNECTED) {
        Serial1.print("IP: ");
        Serial1.println(WiFi.localIP());
        Serial1.print("RSSI: ");
        Serial1.println(WiFi.RSSI());
        context.state = ESP_MQTT_CONNECTING;
        int count = 0;
        client.setTimeout(1000);
        while (!client.connect(HOST, PORT)) {
            delay(100);
            count++;
            Serial1.print(". ");
            if (count > 15) {
                context.err_code = ESP_ERR_MQTT_TCP_FAIL;
                int tcp_err = client.getWriteError();
                Serial1.printf("tcp_err=%d\n", tcp_err);
                return;
            }
        }
        build_MqttCon(&mqtt_msg, &key);
        Serial1.println("wifi connect success");
        client.write(mqtt_msg.buf, mqtt_msg.len);
        context.mqtt_last_connect_time = millis();
    }
    if (millis() - context.wifi_last_connect_time > WIFI_CON_TIMEOUT) {
        WiFi_Con_Err_Pri(WiFi.status());
    }
}

static inline void handle_state_mqtt_con() {
    if (context.mqtt_ready) {
        context.state = ESP_MQTT_SUBSCRIBING;
        Serial1.println("mqtt connect success");
        context.mqtt_ping_time = millis();
        context.mqtt_subscribed_level = 0;
        context.sub_publish_flag = 0;
        context.last_recv_time = millis();
    }
    if (millis() - context.mqtt_last_connect_time > MQTT_CON_TIMEOUT) {
        context.err_code = ESP_ERR_MQTT_TIMEOUT;
    }
}

static inline void handle_state_mqtt_sub() {
    if (context.mqtt_subscribed_level >= NEED_SUBSCRIBE) {
        context.state = ESP_MQTT_ONLINE;
        uint16_t send_len = Build_IoT_Frame(iot_pro_buf, IOT_BUF_SIZE,
                                            NULL,
                                            0, WIFI, STM32, ES_WIFI_CON);
        Serial1.printf("wifi ok %d", send_len);
        printHex(iot_pro_buf, send_len);
        Serial.write(&iot_pro_buf[0], send_len);
        context.mqtt_ping_time = millis();
        return;
    }
    if (!context.sub_publish_flag) {
        Serial1.printf("publish subscription %d\n",
                       context.mqtt_subscribed_level);
        publish_subscription(context.mqtt_subscribed_level);
        return;
    }

    if (millis() - context.last_recv_time > MQTT_SUB_TIMEOUT) {
        context.state = ESP_ERROR;
        context.err_code = ESP_ERR_SUBSCRIBE_TIMEOUT;
    }
}

// static inline void handle_state_mqtt_online() {
   
//     if (context.publish_pending) {
//          Serial1.println("publish");
//         build_MqttPublish(&mqtt_msg, &publish_msg);
//         client.write(mqtt_msg.buf, mqtt_msg.len);
//         context.publish_pending = 0;
//     }
// }
static inline void handle_state_mqtt_online() {
    if (context.publish_pending) {
        Serial1.printf("publish_pending topic_len=%u payload_len=%u state=%u connected=%d\n",
                       publish_msg.topic_size, publish_msg.payload_size,
                       context.state, client.connected());

        if (!client.connected()) {
            Serial1.println("mqtt client disconnected, skip publish");
            context.publish_pending = 0;
            return;
        }

        Serial1.print("publish topic:");
        Serial1.write(publish_msg.topic_buf, publish_msg.topic_size);
        Serial1.println();

        build_MqttPublish(&mqtt_msg, &publish_msg);
        int sent_len = client.write(mqtt_msg.buf, mqtt_msg.len);

        Serial1.printf("mqtt publish len=%u sent=%d\n", mqtt_msg.len, sent_len);
        if (sent_len != mqtt_msg.len) {
            Serial1.println("mqtt publish failed or truncated");
        } else {
            Serial1.println("mqtt publish ok");
        }

        context.publish_pending = 0;
    }
}

void State_Handler() {
    if (context.err_code) {
        context.state = ESP_ERROR;
    }
    switch (context.state) {
        case ESP_IDLE: {
        } break;
        case ESP_ERROR:
            handle_state_esp_err();
            break;
        case ESP_WIFI_CONNECTING:
            handle_state_wifi_con();
            break;
        case ESP_MQTT_CONNECTING:
            handle_state_mqtt_con();
            break;
        case ESP_MQTT_SUBSCRIBING:
            handle_state_mqtt_sub();
            break;
        case ESP_MQTT_ONLINE:
            handle_state_mqtt_online();
            break;
    }
}

// ========== STM32 命令处理 ==========
static inline void wifi_safe_disconnect() {
    WiFi.disconnect(false);
    WiFi.mode(WIFI_STA);
    uint8_t count = 0;
    while (WiFi.status() != WL_DISCONNECTED && count < 100) {
        delay(1);
        count++;
    }
}

void handle_stm32_start(IoT_Protocol_Frame_t* frame) {
#ifdef DEBUG
    Serial1.println("开机命令");
#endif
    wifi_safe_disconnect();
    doc.clear();
    Serial1.print(" recv ");
    Serial1.write(frame->payload, frame->msg_len);
    Serial1.println();
    DeserializationError error =
        deserializeJson(doc, frame->payload, frame->msg_len);
    if (error) {
        context.err_code = ESP_ERR_JSON_PARSE;
        return;
    }
    context.mqtt_ready = 0;
    context.state = ESP_WIFI_CONNECTING;
    if (doc["wifi_name"] && doc["wifi_pass"]) {
        const char* wifi_name = doc["wifi_name"];
        const char* wifi_pass = doc["wifi_pass"];
        WiFi.begin(wifi_name, wifi_pass);
    }
    context.wifi_last_connect_time = millis();
}

void handle_stm32_transmit(IoT_Protocol_Frame_t* frame) {
    publish_msg.payload_size = frame->msg_len;
    memcpy(publish_msg.payload_buf, frame->payload, frame->msg_len);
    Serial1.printf("recv stm32 msg_len=%d",frame->msg_len);
    //printHex(frame->payload, frame->msg_len);
    switch (context.cur_cmd) {
        case SE_QUERY_TIME:
#ifdef DEBUG
            Serial1.println("时间校验消息");
#endif
            publish_msg.topic_size = strlen(mqtt_pub_topics[PUBLISH_CLOUD]);
            memcpy(publish_msg.topic_buf, mqtt_pub_topics[PUBLISH_CLOUD],
                   strlen(mqtt_pub_topics[PUBLISH_CLOUD]));
            break;
        case SE_QUERY_CALENDAR:
#ifdef DEBUG
            Serial1.println("云服务消息");
#endif
             publish_msg.topic_size = strlen(mqtt_pub_topics[PUBLISH_CLOUD]);
            memcpy(publish_msg.topic_buf, mqtt_pub_topics[PUBLISH_CLOUD],
                   strlen(mqtt_pub_topics[PUBLISH_CLOUD]));
            break;
        case SE_QUERY_TEMP:
#ifdef DEBUG
            Serial1.println("云服务消息");
#endif
            publish_msg.topic_size = strlen(mqtt_pub_topics[PUBLISH_CLOUD]);
            memcpy(publish_msg.topic_buf, mqtt_pub_topics[PUBLISH_CLOUD],
                   strlen(mqtt_pub_topics[PUBLISH_CLOUD]));
            break;
        case SE_PROPERTY_POST:
#ifdef DEBUG
            Serial1.println("属性消息");
#endif
             publish_msg.topic_size = strlen(mqtt_pub_topics[PUBLISH_POST]);
            memcpy(publish_msg.topic_buf, mqtt_pub_topics[PUBLISH_POST],
                   strlen(mqtt_pub_topics[PUBLISH_POST]));
            break;
        case SE_PROPERTY_RECV_REPLY:
            Serial1.println("回复消息");
            publish_msg.topic_size = reply_Topic_Create(
                (char*)publish_msg.topic_buf, TOPIC_SIZE, &key);
            break;
        case SE_ALARM_ADD_REPLY:
        case SE_ALARM_DEL_REPLY:
        case SE_ALARM_MOD_REPLY:
        case SE_TEMP_QUERY_REPLY:
        case SE_CALENDAR_QUERY_REPLY:
        case SE_TIME_QUERY_REPLY: {
            uint16_t topic_index = context.cur_cmd - SE_TIME_QUERY_REPLY;
            if (topic_index < SER_REPLY_TYPE) {
                publish_msg.topic_size = strlen(mqtt_ser_reply_topics[topic_index]);
                memcpy(publish_msg.topic_buf, mqtt_ser_reply_topics[topic_index],
                       publish_msg.topic_size);
            } else {
                publish_msg.topic_size = 0;
            }
        } break;

#ifdef DEBUG
            Serial1.println("回复消息");
#endif
        default:
            break;
    }
    context.publish_pending = 1;
}

void handle_stm32_stop(IoT_Protocol_Frame_t* frame) {
#ifdef DEBUG
    Serial1.println("关机命令");
#endif
    client.stop();
    WiFi.disconnect(false);
    context.state = ESP_IDLE;
    context.err_code = ESP_ERR_NONE;
    context.mqtt_ready = 0;
    context.cur_cmd = 0;
    context.publish_pending = false;
}

void on_stm32_frame(IoT_Protocol_Frame_t* frame) {
    Serial1.printf("type %d state=%u\n", frame->cmd_type, context.state);
    bool is_allow = stm32_cmd_check(frame->cmd_type);
    Serial1.printf("allow=%d\n", is_allow);
    if (!is_allow) {
        context.err_code = ESP_ERR_CMD_NOT_ALLOWED;
        return;
    }
    context.cur_cmd = frame->cmd_type;
    switch (frame->cmd_type) {
        case SE_START:
            handle_stm32_start(frame);
            break;
        case SE_QUERY_CALENDAR:
        case SE_QUERY_TEMP:
        case SE_QUERY_TIME:
        case SE_PROPERTY_POST:
        case SE_PROPERTY_RECV_REPLY:
        case SE_ALARM_ADD_REPLY:
        case SE_ALARM_DEL_REPLY:
        case SE_ALARM_MOD_REPLY:
        case SE_TEMP_QUERY_REPLY:
        case SE_CALENDAR_QUERY_REPLY:
        case SE_TIME_QUERY_REPLY:
            handle_stm32_transmit(frame);
            break;
        case SE_STOP:
            handle_stm32_stop(frame);
            break;
        default:
            break;
    }
}

// ========== MQTT 报文解析 ==========
static inline Data_Info Length_Extraction() {
    Data_Info data_info = {0};
    uint8_t count = 0;
    if (ring_avaliable() < 2) {
        return data_info;
    }
    uint16_t length = 0;
    uint16_t multiplier = 1;
    uint8_t encode_byte = 0;
    do {
        if (ring_avaliable() < (uint16_t)2 + count) {
            return data_info;
        }
        encode_byte = ring_peek(1 + count);
        length += (encode_byte & 0x7f) * multiplier;
        multiplier *= 128;
        count++;
    } while ((count < 4) && (encode_byte) & (0x80));
    data_info.len_size = count;
    data_info.frame_size = 1 + count + length;
    data_info.payload_size = length;
    return data_info;
}

Data_Info Mqtt_Parse() {
    Data_Info frame_len = Length_Extraction();
    if (ring_avaliable() >= frame_len.frame_size && frame_len.frame_size > 0) {
        for (int i = 0; i < frame_len.frame_size; i++) {
            context.mqtt_data_buf[i] = ring_peek(i);
        }
        ring_drop(frame_len.frame_size);
        return frame_len;
    }
    frame_len.frame_size = 0;
    return frame_len;
}

static inline void mqtt_con_parse(Data_Info frame_len) {
    uint8_t reply_code =
        reply_conack((char*)context.mqtt_data_buf, frame_len.frame_size);
    if (reply_code == 0) {
        context.mqtt_ready = 1;
    } else {
        if (reply_code == 0xff) {
            context.err_code = ESP_ERR_MQTT_TIMEOUT;
        } else if (reply_code == 4 || reply_code == 5) {
            context.err_code = ESP_ERR_MQTT_AUTH_FAIL;
        } else {
            context.err_code = ESP_ERR_MQTT_TCP_FAIL;
        }
    }
}

static inline void mqtt_sub_parse(Data_Info frame_len) {
    uint8_t reply_code =
        reply_suback((char*)context.mqtt_data_buf, frame_len.frame_size);
    if (reply_code == 1) {
        context.mqtt_subscribed_level++;
        context.sub_publish_flag = 0;
    } else {
        context.state = ESP_ERROR;
        context.err_code = ESP_ERR_MQTT_SUB_FAIL;
    }
}

static inline void mqtt_online_parse(Data_Info frame_len) {
    uint8_t cmd_type = 0;
    uint16 index = 1 + frame_len.len_size;
    uint8_t pack_type = context.mqtt_data_buf[0] & 0xf0;
    printHex(context.mqtt_data_buf, frame_len.payload_size);
    if (pack_type != 0x30) {
        return;
    }
    if (index + 2 > frame_len.frame_size) {
        return;
    }
    uint16_t topic_len = (context.mqtt_data_buf[index] << 8) |
                         (context.mqtt_data_buf[index + 1]);
    uint8_t* topic = &context.mqtt_data_buf[index + 2];
    for(int i = 0; i < SUBSCRIBE_TYPE; i++) {
        if (topic_len == strlen(mqtt_sub_topics[i]) &&
            memcmp(topic, mqtt_sub_topics[i], topic_len) == 0) {
            cmd_type = i + 2;
            break;
        }
    }
    index += topic_len + 2;
    int payload_len = frame_len.frame_size - index;
    if (payload_len < 0) {
        return;
    }
    uint16_t send_len = Build_IoT_Frame(iot_pro_buf, IOT_BUF_SIZE,
                                        &context.mqtt_data_buf[index],
                                        payload_len, WIFI, STM32, cmd_type);
    Serial1.println("esp send:");
   // printHex(iot_pro_buf, send_len);
    Serial.write(&iot_pro_buf[0], send_len);
}

void Mqtt_Recv_Handler() {
    if (context.state < ESP_MQTT_CONNECTING) {
        return;
    }
    while (client.available()) {
        uint8_t data = client.read();
        ring_inputbyte(data);
    }
#if DEBUG
    if (ring_avaliable() != last_len) {
        Serial1.printf("ring_avaliable=%d\n", ring_avaliable());
        last_len = ring_avaliable();
    }
#endif
    while (true) {
        Data_Info frame_len = Mqtt_Parse();
        if (frame_len.frame_size == 0) {
            break;
        }
#if DEBUG
        Serial1.printf("frame_len=%d\n", frame_len.frame_size);
        Serial1.printf("state=%d\n", context.state);
#endif
        if (context.state == ESP_MQTT_CONNECTING) {
            mqtt_con_parse(frame_len);
        }
        if (context.state == ESP_MQTT_SUBSCRIBING) {
            mqtt_sub_parse(frame_len);
        }
        if (context.state == ESP_MQTT_ONLINE) {
            mqtt_online_parse(frame_len);
        }
    }
}

void setup() {
    Serial1.begin(115200);
    yield();
    Serial.begin(115200);
    yield();
    delay(1000);
    yield();
    Create_Mqtt_Key(&key, (char*)CLIENT_ID, (char*)USER_NAME, (char*)PASSWORD);
    yield();
    WiFi.disconnect(false);
    yield();
    WiFi.mode(WIFI_STA);
    yield();
    Serial1.println("\r\n========================");
    Serial1.println("ESP8266 已成功启动！");
    Serial1.println("========================\r\n");
    yield();
    memset(&context, 0, sizeof(ESP_Context_t));
    yield();
}

void loop() {
    yield();
    while (Serial.available() > 0) {
        uint8_t byte = Serial.read();
        IoT_Protocol_InputByte(byte);
    }
    IoT_Protocol_Parse(on_stm32_frame);
    State_Handler();
    Mqtt_Recv_Handler();
    Mqtt_Ping_Task();
}