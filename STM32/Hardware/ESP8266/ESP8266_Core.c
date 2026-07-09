#include "ESP8266_Core.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ESP8266_Config.h"
#include "Events.h"
#include "IoT_Protocol.h"
#include "IoT_Usart.h"
#include "RTC_Func.h"
#include "Voice.h"
#include "WS2812_Core.h"
#include "base.h"
#include "config.h"
#include "flash_config.h"
#include "json.h"
#include "stm32f4xx.h"
#include "use.h"

Flash_Event_t sys_flash_event;
Flash_Event_t log_flash_event;
Flash_Event_t wifi_flash_event;
static UsartFunc_Config usart_config = {0};
static RTC_DataTime_t now_time;
#define JSON_BUF_SIZE 1024
char json_buf[JSON_BUF_SIZE];
char txt_buf[512];
char tpic[200];
char now_id[10];
static uint16_t send_id = 0;
uint16_t wifi_connected = 0;
// ?????????
static uint8_t frame_buf[ESP8266_TX_DMA_BUF_SIZE];
// ?????DMA??????
static uint8_t dma_tx_buf[ESP8266_TX_DMA_BUF_SIZE];
// ?????DMA??????
static uint8_t dma_rx_buf[ESP8266_RX_DMA_BUF_SIZE];
IoT_Usart_t esp8266_IoT;

static inline uint8_t hex_char_to_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
}

int hex_string_decode_inplace(char* buf) {
    if (buf == NULL) return 0;
    int str_len = strlen(buf);
    int byte_len = str_len / 2;
    for (int i = 0; i < byte_len; i++) {
        uint8_t high = hex_char_to_val(buf[i * 2]);
        uint8_t low = hex_char_to_val(buf[i * 2 + 1]);
        buf[i] = (high << 4) | low;  // ???????????????????
    }
    // ??????β??????? ASCII ??
    memset(buf + byte_len, 0, str_len - byte_len);
    return byte_len;
}
static uint8_t Dma_Irq_Channel[8] = {
    DMA1_Stream0_IRQn, DMA1_Stream1_IRQn, DMA1_Stream2_IRQn, DMA1_Stream3_IRQn,
    DMA1_Stream4_IRQn, DMA1_Stream5_IRQn, DMA1_Stream6_IRQn, DMA1_Stream7_IRQn};
static inline uint8_t Get_Dma_Irq_Channel(DMA_Stream_TypeDef* dma_channel) {
    uint32_t base = (uint32_t)dma_channel;
    uint32_t index = (base - (uint32_t)(DMA1_Stream0)) / 0x18;
    return Dma_Irq_Channel[index];
}
static inline void printHex(const uint8_t* data, int len) {
    char hex_str[100];
    for (int i = 0; i < len; i++) {
        // ?????????? 2 λ 16 ??????м?????
        sprintf(hex_str, "%02X ", data[i]);
    }
    print_str(0, 7, hex_str);
}
// ????????????????д???????
static inline void ESP8266_Config_Load() {
    UsartDevice_Config* usart_device_config = &usart_config.usart_config;
    Dma_Arg* usart_rx_dma_arg = &usart_config.rx_dma_arg;
    Dma_Arg* usart_tx_dma_arg = &usart_config.tx_dma_arg;
    // ????????
    usart_device_config->RX_port = ESP8266_RX_PORT;
    usart_device_config->TX_port = ESP8266_TX_PORT;
    usart_device_config->RX_pin = ESP8266_RX_PIN;
    usart_device_config->TX_pin = ESP8266_TX_PIN;
    usart_device_config->baud = ESP8266_BAUD;
    usart_device_config->usart = ESP8266_USART;
    // ?????DMA????
    usart_rx_dma_arg->dma_stream = ESP8266_RX_DMA_STREAM;
    usart_rx_dma_arg->dma_mem_addr = (uint32_t)dma_rx_buf;
    usart_rx_dma_arg->dma_periph_addr = (uint32_t)ESP8266_PER_ADDR;
    usart_rx_dma_arg->dma_buf_size = ESP8266_RX_DMA_BUF_SIZE;
    usart_rx_dma_arg->dma_priority = 1;
    usart_rx_dma_arg->channel = ESP8266_RX_DMA_CHANNEL;
    // ????дDMA????
    usart_tx_dma_arg->dma_stream = ESP8266_TX_DMA_STREAM;
    usart_tx_dma_arg->dma_mem_addr = (uint32_t)dma_tx_buf;
    usart_tx_dma_arg->dma_periph_addr = (uint32_t)ESP8266_PER_ADDR;
    usart_tx_dma_arg->dma_buf_size = ESP8266_TX_DMA_BUF_SIZE;
    usart_tx_dma_arg->dma_priority = 1;
    usart_tx_dma_arg->channel = ESP8266_TX_DMA_CHANNEL;
}

int Alarm_Property_Json_Build(char* json, uint16_t json_len, uint16_t id) {
    if (!json || json_len == 0) {
        return 0;
    }
    int write_index = 0;
    uint8_t first = 1;

    int n = snprintf(json, json_len,
                     "{\"id\":\"%u\",\"version\":\"1.0\","
                     "\"params\":{\"Alarm\":{\"value\":[",
                     id);
    if (n < 0 || n >= json_len) {
        return 0;
    }
    write_index = n;
    uint8_t alarm_count = 0;
    for (uint8_t i = 0; i < RTC_ALARM_MAX_COUNT; i++) {
        AlarmSlot_t* slot = &alarm_slots.slots[i];
        if (!(slot->alarm_flag & ALARM_FLAG_USED)) {
            continue;
        }
        AlarmRule_t* rule =
            &slot->rule;  // ??????????????2?????????????????????????

        if (!first) {
            int ret = snprintf(json + write_index, json_len - write_index, ",");
            if (ret < 0 || ret >= json_len - write_index) {
                return 0;
            }
            write_index += ret;
        }
        first = 0;

        int ret =
            snprintf(json + write_index, json_len - write_index,
                     "{\"alarm_id\":%lu,\"version\":%lu,\"type\":%u,"
                     "\"year\":%u,\"month\":%u,\"day\":%u,\"hour\":%u,"
                     "\"minute\":%u,\"second\":%u,\"week_mask\":%u}",
                     (unsigned long)i, (unsigned long)slot->version, rule->type,
                     rule->year, rule->month, rule->day, rule->hour,
                     rule->minute, rule->second, rule->week_mask);
        if (ret < 0 || ret >= json_len - write_index) {
            return 0;
        }
        alarm_count++;
        write_index += ret;
    }

    int ret = snprintf(json + write_index, json_len - write_index, "]}}}");
    if (ret < 0 || ret >= json_len - write_index) {
        return 0;
    }
    write_index += ret;

    return write_index;
}
uint8_t post_count = 0, temp = 0;
void Alarm_Property_Post(uint16_t id) {
    int json_len = Alarm_Property_Json_Build(json_buf, JSON_BUF_SIZE, id);
    if (json_len <= 0) {
        return;
    }
    uint16_t frame_len =
        Build_IoT_Frame(frame_buf, ESP8266_TX_DMA_BUF_SIZE, (uint8_t*)json_buf,
                        json_len, STM32, WIFI, SE_PROPERTY_POST);

    UsartFunc_Send(&esp8266_IoT.usart_func, frame_buf, frame_len);
}
void Reply_Ack(int id, int code, uint8_t cmd_type) {
    int index = 0;
    if (code == REPLAY_SUCCESS) {
        index = 0;
    } else if (code == REPLAY_ERROR) {
        index = 1;
    } else if (code == REPLAY_ERROR_HARDWARE) {
        index = 2;
    }

    uint8_t need_data =
        (cmd_type >= SER_REPLY_START && cmd_type <= SER_REPLY_END);
    // ??id?????,??????id
    if (need_data) {
        sprintf(json_buf,
                "{\"id\": \"%d\",\"code\": %d,\"msg\": \"%s\",\"data\": {}}",
                id, code, ESP_Replay_Code_Msg[index]);
    } else {
        sprintf(json_buf, "{\"id\": \"%d\",\"code\": %d,\"msg\": \"%s\"}", id,
                code, ESP_Replay_Code_Msg[index]);
    }

    uint16_t len =
        Build_IoT_Frame(frame_buf, ESP8266_TX_DMA_BUF_SIZE, (uint8_t*)json_buf,
                        strlen(json_buf), STM32, WIFI, cmd_type);
    UsartFunc_Send(&esp8266_IoT.usart_func, frame_buf, len);
}
// ESP8266???????????
void Cloud_Set(IoT_Protocol_Frame_t* frame) {
    JsonObj_t root;
    JsonObj_t params;
    Json_ParseRoot((char*)frame->payload, frame->msg_len, &root);
    int id = 0;
    if (JsonObj_GetString(&root, "id", now_id, sizeof(now_id))) {
        id = atoi(now_id);
        Reply_Ack(id, REPLAY_SUCCESS, SE_PROPERTY_RECV_REPLY);
    }
    if (!JsonObj_GetObj(&root, "params", &params)) {
        return;
    }
    // ???????????
    int color = 0;
    Kv_Enable();
    if (JsonObj_GetInt(&params, "lamp_color", &color)) {
        // print_str(0, 3, "lamp_color:");
        sys_config.default_color = color;
        Kv_AddInt("lamp_color", color);
        Lamp_SetColor(color);
    }
    int bright = 0;
    if (JsonObj_GetInt(&params, "lamp_brightness", &bright)) {
        Kv_AddInt("lamp_brightness", bright);
        Lamp_SetBrightness(bright);
    }
    // ?????????????
    int volume = 0;
    if (JsonObj_GetInt(&params, "volume", &volume)) {
        sys_config.volume = volume;
        Kv_AddInt("volume", volume);
        Voice_Volume_Set(volume);
    }
    // ????????????
    if (JsonObj_GetString(&params, "city", sys_config.city, CITY_SIZE)) {
        Kv_AddChar("city", sys_config.city);
    }
    if (Property_Json_Build(json_buf, JSON_BUF_SIZE, id)) {
        uint16_t len = Build_IoT_Frame(frame_buf, ESP8266_TX_DMA_BUF_SIZE,
                                       (uint8_t*)json_buf, strlen(json_buf),
                                       STM32, WIFI, SE_PROPERTY_POST);
        UsartFunc_Send(&esp8266_IoT.usart_func, frame_buf, len);
    }
    // ?洢??????
    sys_flash_event.id = STORAGE_ID_SYS_CONFIG;
    sys_flash_event.data = &sys_config;
    sys_flash_event.len = sizeof(sys_config);
    Event_Push(FLASH_EVENT, &sys_flash_event);
}

void Cloude_Calendar_Handler(IoT_Protocol_Frame_t* frame) {
    JsonObj_t root, params;
    memset(txt_buf, 0, sizeof(txt_buf));
    memset(now_id, 0, sizeof(now_id));
    if (!Json_ParseRoot((char*)frame->payload, frame->msg_len, &root)) return;
    if (!JsonObj_GetObj(&root, "params", &params)) return;

    int id = -1;
    if (JsonObj_GetString(&root, "id", now_id, sizeof(now_id))) {
        id = atoi(now_id);
    }
    Reply_Ack(id, REPLAY_SUCCESS, SE_CALENDAR_QUERY_REPLY);

    if (!JsonObj_GetString(&params, "festival_name", txt_buf,
                           sizeof(txt_buf))) {
        return;
    }

    // ??????Hex ???????????????? GB2312 ?????
    hex_string_decode_inplace(txt_buf);

    // ???ι????? GB2312 ?? TTS ???棬???????
    Voice_TTS(txt_buf);
}

void Cloude_Temp_Handler(IoT_Protocol_Frame_t* frame) {
    JsonObj_t root, params;
    char city[32] = {0};
    char weather_des[32] = {0};
    int low_temp = 0;
    int high_temp = 0;
    memset(txt_buf, 0, sizeof(txt_buf));
    memset(now_id, 0, sizeof(now_id));
    if (!Json_ParseRoot((char*)frame->payload, frame->msg_len, &root)) return;
    if (!JsonObj_GetObj(&root, "params", &params)) return;

    int id = -1;
    if (JsonObj_GetString(&root, "id", now_id, sizeof(now_id))) {
        id = atoi(now_id);
    }
    Reply_Ack(id, REPLAY_SUCCESS, SE_TEMP_QUERY_REPLY);

    if (!JsonObj_GetString(&params, "city", city, sizeof(city))) return;
    if (!JsonObj_GetString(&params, "weather_des", weather_des,
                           sizeof(weather_des)))
        return;
    if (!JsonObj_GetInt(&params, "high_temperature", &high_temp)) return;
    if (!JsonObj_GetInt(&params, "low_temperature", &low_temp)) return;

    // ????????????????? GB2312
    hex_string_decode_inplace(city);
    hex_string_decode_inplace(weather_des);

    if (!JsonObj_GetString(&params, "tpic", tpic, sizeof(tpic))) {
        // ?????????? GB2312?????????????????????????
        // GB2312?????????????
        snprintf(txt_buf, sizeof(txt_buf), "当前城市%s天气%s温度%d到%d度", city,
                 weather_des, low_temp, high_temp);
    } else {
        hex_string_decode_inplace(tpic);
        snprintf(txt_buf, sizeof(txt_buf),
                 "当前城市%s天气%s温度%d到%d度,出门注意:%s,", city, weather_des,
                 low_temp, high_temp, tpic);
    }
    Voice_TTS(txt_buf);
}
void Cloude_Del_Alarm(IoT_Protocol_Frame_t* frame) {
    JsonObj_t root, params;
    char* p;

    if (!Json_ParseRoot((char*)frame->payload, frame->msg_len, &root)) {
        return;
    }
    if (!JsonObj_GetObj(&root, "params", &params)) {
        return;
    }
    int id = -1;
    if (JsonObj_GetString(&root, "id", now_id, sizeof(now_id))) {
        id = atoi(now_id);
    }

    Reply_Ack(id, REPLAY_SUCCESS, SE_ALARM_DEL_REPLY);
    if (!JsonObj_GetString(&params, "del_str", txt_buf, sizeof(txt_buf))) {
        return;
    }
    p = strtok(txt_buf, ",");
    while (p != NULL) {
        uint8_t slot = (uint8_t)atoi(p);
        RTCFunc_Alarm_Delete(slot);
        p = strtok(NULL, ",");
    }
    Alarm_Property_Post(send_id++);
    Flash_Event_t alarm_slots_event = {0};
    alarm_slots_event.id = STORAGE_ID_ALARM_DATA;
    alarm_slots_event.len = sizeof(alarm_slots);
    alarm_slots_event.data = &alarm_slots;
    Event_Push(FLASH_EVENT, &alarm_slots_event);
}
void Cloude_Mod_Alarm(IoT_Protocol_Frame_t* frame) {
    JsonObj_t root, params;
    int val;

    if (!Json_ParseRoot((char*)frame->payload, frame->msg_len, &root)) {
        return;
    }
    if (!JsonObj_GetObj(&root, "params", &params)) {
        return;
    }
    int id = -1;
    if (JsonObj_GetString(&root, "id", now_id, sizeof(now_id))) {
        id = atoi(now_id);
    }
    Reply_Ack(id, REPLAY_SUCCESS, SE_ALARM_MOD_REPLY);
    AlarmRule_t alarm = {0};
    if (JsonObj_GetInt(&params, "year", &val)) alarm.year = (uint16_t)val;
    if (JsonObj_GetInt(&params, "month", &val)) alarm.month = (uint8_t)val;
    if (JsonObj_GetInt(&params, "day", &val)) alarm.day = (uint8_t)val;
    if (JsonObj_GetInt(&params, "type", &val)) alarm.type = (uint8_t)val;
    if (JsonObj_GetInt(&params, "hour", &val)) alarm.hour = (uint8_t)val;
    if (JsonObj_GetInt(&params, "minute", &val)) alarm.minute = (uint8_t)val;
    if (JsonObj_GetInt(&params, "second", &val)) alarm.second = (uint8_t)val;
    if (JsonObj_GetInt(&params, "week_mask", &val))
        alarm.week_mask = (uint8_t)val;

    int slot = 0;
    if (JsonObj_GetInt(&params, "slot", &slot)) {
        RTCFunc_Alarm_Modify((uint32_t)slot, &alarm);
    }
    Alarm_Property_Post(send_id++);
    Flash_Event_t alarm_slots_event = {0};
    alarm_slots_event.id = STORAGE_ID_ALARM_DATA;
    alarm_slots_event.len = sizeof(alarm_slots);
    alarm_slots_event.data = &alarm_slots;
    Event_Push(FLASH_EVENT, &alarm_slots_event);
}
void Cloude_Time_Handler(IoT_Protocol_Frame_t* frame) {
    JsonObj_t root, params;
    int val;
    RTC_DataTime_t time = {0};

    if (!Json_ParseRoot((char*)frame->payload, frame->msg_len, &root)) {
        return;
    }
    if (!JsonObj_GetObj(&root, "params", &params)) {
        return;
    }
    int id = -1;
    if (JsonObj_GetString(&root, "id", now_id, sizeof(now_id))) {
        id = atoi(now_id);
    }
    Reply_Ack(id, REPLAY_SUCCESS, SE_TIME_QUERY_REPLY);
    if (!JsonObj_GetInt(&params, "year", &val)) return;
    time.year = (uint16_t)val;
    if (!JsonObj_GetInt(&params, "month", &val)) return;
    time.month = (uint8_t)val;
    if (!JsonObj_GetInt(&params, "day", &val)) return;
    time.day = (uint8_t)val;
    if (!JsonObj_GetInt(&params, "hour", &val)) return;
    time.hour = (uint8_t)val;
    if (!JsonObj_GetInt(&params, "minute", &val)) return;
    time.minute = (uint8_t)val;
    if (!JsonObj_GetInt(&params, "second", &val)) return;
    time.second = (uint8_t)val;
    JsonObj_GetInt(&params, "weekday", &val);
    time.weekday = (uint8_t)val;

    RTCBase_SetTime(&time);
    time_check = 1;
}
void Cloude_Add_Alarm(IoT_Protocol_Frame_t* frame) {
    JsonObj_t root, params;
    int val;

    if (!Json_ParseRoot((char*)frame->payload, frame->msg_len, &root)) {
        return;
    }
    if (!JsonObj_GetObj(&root, "params", &params)) {
        return;
    }
    int id = -1;
    if (JsonObj_GetString(&root, "id", now_id, sizeof(now_id))) {
        id = atoi(now_id);
    }
    Reply_Ack(id, REPLAY_SUCCESS, SE_ALARM_ADD_REPLY);
    AlarmRule_t alarm = {0};
    if (JsonObj_GetInt(&params, "year", &val)) alarm.year = (uint16_t)val;
    if (JsonObj_GetInt(&params, "month", &val)) alarm.month = (uint8_t)val;
    if (JsonObj_GetInt(&params, "day", &val)) alarm.day = (uint8_t)val;
    if (JsonObj_GetInt(&params, "type", &val)) alarm.type = (uint8_t)val;
    if (JsonObj_GetInt(&params, "hour", &val)) alarm.hour = (uint8_t)val;
    if (JsonObj_GetInt(&params, "minute", &val)) alarm.minute = (uint8_t)val;
    if (JsonObj_GetInt(&params, "second", &val)) alarm.second = (uint8_t)val;
    if (JsonObj_GetInt(&params, "week_mask", &val))
        alarm.week_mask = (uint8_t)val;

    RTCFunc_Alarm_Insert(&alarm);

    Alarm_Property_Post(send_id++);
    Flash_Event_t alarm_slots_event = {0};
    alarm_slots_event.id = STORAGE_ID_ALARM_DATA;
    alarm_slots_event.len = sizeof(alarm_slots);
    alarm_slots_event.data = &alarm_slots;
    Event_Push(FLASH_EVENT, &alarm_slots_event);
}
void ESP8266_Frame_Handler(IoT_Protocol_Frame_t* frame) {
    print_str(0, 1, "ESP8266_FRAME_PARSE");
    print_int(0, 2, frame->cmd_type);
    switch (frame->cmd_type) {
        case ES_WIFI_CON:
            print_str(0, 1, "wifi con success");
            wifi_connected = WIFI_CONNECTED_SUCCESS;
            ESP8266_Time_Check();
            break;
        case ES_SET:
            print_str(0, 1, "cloud set");
            Cloud_Set(frame);
            break;
        case ES_MSG_TIME:
            print_str(0, 1, "cloud msg time");
            Cloude_Time_Handler(frame);
            break;
        case ES_MSG_CALENDAR:
            print_str(0, 1, "cloud msg calendar");
            Cloude_Calendar_Handler(frame);
            break;
        case ES_MSG_TEMP:
            print_str(0, 1, "cloud msg temp");
            Cloude_Temp_Handler(frame);
            break;
        case ES_ADD_ALARM:
            print_str(0, 1, "cloud add alarm");
            Cloude_Add_Alarm(frame);
            break;
        case ES_DEL_ALARM:
            print_str(0, 1, "cloud del alarm");
            Cloude_Del_Alarm(frame);
            break;
        case ES_MOD_ALARM:
            print_str(0, 1, "cloud mod alarm");
            Cloude_Mod_Alarm(frame);
            break;
        default:
            break;
    }
}
void ESP8266_Idle_Handler(void* context) {
    IoT_NewDataPush(&esp8266_IoT);
    Event_Push(ESP8266_FRAME_PARSE, &esp8266_IoT.protocol);
}
void ESP8266_Init() {
    ESP8266_Config_Load();
    UsartFunc_t* usart = &esp8266_IoT.usart_func;
    UsartFunc_Init(usart, ESP8266_Idle_Handler, NULL, &usart_config);
    NVIC_Configuration(Get_Dma_Irq_Channel(ESP8266_RX_DMA_STREAM), 0, 2);
}

void DMA1_Stream5_IRQHandler(void) {
    if (DMA_GetITStatus(ESP8266_RX_DMA_STREAM, DMA_IT_TCIF5) != RESET) {
        // print_str(0,3,"tcif1");
        IoT_NewDataPush(&esp8266_IoT);
        Event_Push(ESP8266_FRAME_PARSE, &esp8266_IoT.protocol);
        DMA_ClearITPendingBit(ESP8266_RX_DMA_STREAM, DMA_IT_TCIF5);
    }
    if (DMA_GetITStatus(ESP8266_RX_DMA_STREAM, DMA_IT_HTIF5) != RESET) {
        // print_str(0,3,"htif1");
        IoT_NewDataPush(&esp8266_IoT);
        Event_Push(ESP8266_FRAME_PARSE, &esp8266_IoT.protocol);
        DMA_ClearITPendingBit(ESP8266_RX_DMA_STREAM, DMA_IT_HTIF5);
    }
}
void ESP8266_Start(const char* ssid, const char* password) {
    int json_len =
        sprintf(json_buf, "{\"wifi_name\": \"%s\",\"wifi_pass\": \"%s\"}", ssid,
                password);
    uint16_t len =
        Build_IoT_Frame(frame_buf, ESP8266_TX_DMA_BUF_SIZE, (uint8_t*)json_buf,
                        json_len, STM32, WIFI, SE_START);
    UsartFunc_Send(&esp8266_IoT.usart_func, frame_buf, len);
}
void ESP8266_Temp() {
    Kv_Enable();
    Kv_AddChar("city", sys_config.city);
    uint16_t json_len =
        Event_Json_Build(json_buf, JSON_BUF_SIZE, send_id++, "weather");
    if (json_len > 0) {
        uint16_t len = Build_IoT_Frame(frame_buf, ESP8266_TX_DMA_BUF_SIZE,
                                       (uint8_t*)json_buf, json_len, STM32,
                                       WIFI, SE_QUERY_TEMP);
        UsartFunc_Send(&esp8266_IoT.usart_func, frame_buf, len);
    }
}
void ESP8266_Calendar() {
    Kv_Enable();
    Kv_AddInt("year", now_time.year);
    Kv_AddInt("month", now_time.month);
    Kv_AddInt("day", now_time.day);
    uint16_t json_len =
        Event_Json_Build(json_buf, JSON_BUF_SIZE, send_id++, "calendar");
    if (json_len > 0) {
        uint16_t len = Build_IoT_Frame(frame_buf, ESP8266_TX_DMA_BUF_SIZE,
                                       (uint8_t*)json_buf, json_len, STM32,
                                       WIFI, SE_QUERY_CALENDAR);
        UsartFunc_Send(&esp8266_IoT.usart_func, frame_buf, len);
    }
}
void ESP8266_Time_Check() {
    Kv_Enable();
    Kv_AddInt("NULL", 0);
    uint16_t json_len = Event_Json_Build(json_buf, JSON_BUF_SIZE, send_id++,
                                         "TimeVerification");
    if (json_len > 0) {
        uint16_t len = Build_IoT_Frame(frame_buf, ESP8266_TX_DMA_BUF_SIZE,
                                       (uint8_t*)json_buf, json_len, STM32,
                                       WIFI, SE_QUERY_TIME);
        UsartFunc_Send(&esp8266_IoT.usart_func, frame_buf, len);
    }
}
