#include "Bluetooth.h"
#include "ESP8266_Config.h"
#include "ESP8266_Core.h"
#include "IWDG.h"
#include "IoT_Protocol.h"
#include "RTC_Base.h"
#include "RTC_Func.h"
#include "StorageModule.h"
#include "Voice.h"
#include "WS2812_Core.h"
#include "WS2812_Function.h"
#include "base.h"
#include "key.h"
#include "main_config.h"
#include "spi_config.h"
#include "stm32f4xx.h"
#include "use.h"

// 按键0控制灯光
#define KEY1_PORT GPIOD
#define KEY1_PIN GPIO_Pin_8
#define ALARM_KEY_GPIO GPIOB
#define ALARM_KEY_PIN GPIO_Pin_0
Gpio_Base key1_gpio;
uint8_t key1_id = 0;
Gpio_Base alarm_key_gpio;
uint8_t alarm_key_id = 0;
// 宏定义
// 时间显示间隔
#define TIME_SHOW_INTERVAL 1000
// 时间校准检查标志
uint8_t time_check = 0;
// 时间字符串长度
#define TIME_STR_LEN 32
char time_str[TIME_STR_LEN];
// RTC时间
RTC_DataTime_t rtc_time;
// 上次显示时间
uint32_t time_last_show = 0;
// 时间校准间隔，1000*60*60*12，即12小时校准一次
#define TIME_CHECK_INTERVAL 1000 * 60 * 60 * 12UL
// 是否需要检查时间
uint32_t is_check = 1;

// wifi连接次数
uint8_t wifi_connect_count = 0;
// WIFI连接时间，连接超过25秒还未成功则重新连接
uint32_t wifi_connect_time = 0;

Spi_Device spi_device;
void (*Frame_Handler[3])(IoT_Protocol_Frame_t*) = {
    ESP8266_Frame_Handler, Voice_Frame_Handler, BLE_Frame_Handler};

////------------------------------------函数声明--------------------------------------//
// 初始化函数
static void Init();
// 从flash中读取配置
static void Load_Config();
// 标志位检查
static void FlagCheck();
// 时间显示
static void TimeShow();
// 事件循环
static void Event_Loop();

// 按键0控制灯光
void key0_ctl_lamp(void* arg);

int main() {
    Init();
    Load_Config();
    ESP8266_Start("chengyu", "123456789");
    Voice_TTS("正在连接网络");
    time_last_show = get_sys_tick();
    wifi_connect_time = get_sys_tick();
    while (1) {
        Key_Loop();
        TimeShow();
        Event_Loop();
        FlagCheck();
        IWDG_Feed();
    }
}

// 按键0控制灯光
void key0_ctl_lamp(void* arg) {
    // print_str(0, 3, "key0_ctl_lamp");
    if (lamp_state == LAMP_OFF) {
        //   print_str(0, 4, "LAMP_OFF");
        Lamp_Start();
        lamp_state = LAMP_ON;
    } else {
        //   print_str(0, 4, "LAMP_ON ");
        Lamp_Stop();
        lamp_state = LAMP_OFF;
    }
}

static void Init() {
    key1_gpio.port = KEY1_PORT;
    key1_gpio.pin = KEY1_PIN;
    alarm_key_gpio.port = ALARM_KEY_GPIO;
    alarm_key_gpio.pin = ALARM_KEY_PIN;
    user_init();
    // 初始化系统滴答
    Sys_Tick_Init();
    print_str(0, 0, "Sys_Tick_Init");
    // 初始化flash
    Flash_Init(&spi_device);
    //Flash_Original(&spi_device);
    uint32_t temp = 0;
    // Flash_Original(&spi_device);
    Flash_Enable(&spi_device, &temp);
    print_str(0, 0, "Flash_Enable");

    // 初始化按键
    key1_id = Key_Create(&key1_gpio);
    Key_ShortPress_Register(key1_id, key0_ctl_lamp, NULL);
    alarm_key_id = Key_Create(&alarm_key_gpio);
    Key_ShortPress_Register(alarm_key_id, Alarm_OFF, NULL);
    print_str(0, 0, "Key_ShortPress_Register");

    // 初始化灯光
    Lamp_Init();
    print_str(0, 0, "Lamp_Init");
    Voice_Init();
    print_str(0, 0, "Voice_Init");

    // 初始化独立看门狗
    IWDG_Init(4, 1000);
    print_str(0, 0, "IWDG_Init");

    // 初始化ESP8266
    ESP8266_Init();
    print_str(0, 0, "ESP8266_Init");
}

static void Load_Config() {
    System_Error_t error =
        Flash_Read_Config(&spi_device, STORAGE_ID_SYS_CONFIG,
                          (uint8_t*)&sys_config, sizeof(sys_config));
    error = Flash_Read_Config(&spi_device, STORAGE_ID_ALARM_DATA,
                              (uint8_t*)&alarm_slots, sizeof(alarm_slots));
    if (error.all != 0) {
        RTC_Load_Failed();
    }
    // 初始化RTC
    RTCFunc_Alarm_Init(&rtc_time);
    print_str(0, 0, "RTCFunc_Alarm_Init");

    if (config_version_map[STORAGE_ID_SYS_CONFIG] != 0) {
        Lamp_SetColor_Off(sys_config.default_color);
        Voice_Volume_Set(sys_config.volume);
    }
}
static void FlagCheck() {
    // 时间同步完成
    if (time_check == 1) {
        RTCFunc_Enable();
        time_check = 2;
    }
    // 定时校准时间
    if (is_check == TIME_CHECK_INTERVAL) {
        ESP8266_Time_Check();
    }
    // 如果wifi没有连接，并且超过25秒没有连接成功，则重新连接
    if (!wifi_connected && get_sys_tick() - wifi_connect_time > 25000) {
        wifi_connect_count++;
        wifi_connect_time = get_sys_tick();
        ESP8266_Start("chengyu", "123456789");
        Voice_TTS("正在连接网络");
    }
    if (wifi_connect_count == 3) {
        Voice_TTS("网络连接失败，请检查网络配置");
    }
    if (wifi_connected == WIFI_CONNECTED_SUCCESS) {
        Voice_TTS("网络连接成功");
        wifi_connected = WIFI_CONNECTED_BROADCAST;
    }
}
void TimeShow() {
    if (time_check && get_sys_tick() - time_last_show > 1000) {
        time_last_show = get_sys_tick();
        RTCBase_GetTime(&rtc_time);
        print_str(0, 1, "now time:");
        sprintf(time_str, "%d-%02d-%02d %02d:%02d:%02d", rtc_time.year,
                rtc_time.month, rtc_time.day, rtc_time.hour, rtc_time.minute,
                rtc_time.second);
        print_str(0, 2, time_str);
        is_check++;
    }
}
static void Event_Loop() {
    Event_t* ev = NULL;
    while (Event_Pop(&ev)) {
        if (ev != NULL) {
            switch (ev->id) {
                case ESP8266_FRAME_PARSE:
                case VOICE_FRAME_PARSE:
                case BLE_FRAME_PARSE:
                    IoT_Protocol_Parse((IoT_Protocol_Buf_t*)ev->data,
                                       Frame_Handler[ev->id]);
                    break;
                case FLASH_EVENT: {
                    Flash_Event_t* flash_event = (Flash_Event_t*)ev->data;
                    Flash_Write_Data(&spi_device, flash_event->id,
                                     flash_event->data, flash_event->len,
                                     CONFIG_FLASH);
                } break;
                case TEMP_QUERY_EVENT:
                    ESP8266_Temp();
                    break;
                case CALENDAR_QUEUE_EVENT:
                    ESP8266_Calendar();
                    break;
                case ALARM_SYSTEM_EVENT:
                    system_alarm_task();
                    break;
                default:
                    break;
            }
            ev = NULL;
        }
    }
}
// int main() {
//     key1_gpio.port = KEY1_PORT;
//     key1_gpio.pin = KEY1_PIN;
//     user_init();
//     Sys_Tick_Init();
//     print_str(0, 0, "Sys_Tick_Init");

//     Flash_Init(&spi_device);
//     //Flash_Original(&spi_device);
//     uint32_t temp = 0;
//     // Flash_Original(&spi_device);
//     Flash_Enable(&spi_device, &temp);
//     print_str(0, 0, "Flash_Enable");
//     System_Error_t error =
//         Flash_Read_Config(&spi_device, STORAGE_ID_SYS_CONFIG,
//                           (uint8_t*)&sys_config, sizeof(sys_config));
//     if (error.all != 0) {
//         print_str(0, 1, Err_Str[error.bits.module][error.bits.errno]);
//     }
//     print_str(0, 2, "config addr:");
//     print_int(0, 3, flash_map.config_addrs[STORAGE_ID_SYS_CONFIG]);
//     print_str(0, 4, "default_color:");
//     print_int(0, 5, sys_config.default_color);
//     sys_config.default_color = 8;
//     Flash_Write_Data(&spi_device, STORAGE_ID_SYS_CONFIG,
//     (uint8_t*)&sys_config,
//                      sizeof(sys_config), CONFIG_FLASH);
//     error = Flash_Read_Config(&spi_device, STORAGE_ID_SYS_CONFIG,
//                               (uint8_t*)&sys_config, sizeof(sys_config));
//     if (error.all != 0) {
//         print_str(0, 4, Err_Str[error.bits.module][error.bits.errno]);
//     }
//     print_str(0, 6, "config addr:");
//     print_int(0, 7, flash_map.config_addrs[STORAGE_ID_SYS_CONFIG]);
//     print_str(0, 8, "default_color:");
//     print_int(0, 9, sys_config.default_color);

//     while (1) {
//     }
// }
