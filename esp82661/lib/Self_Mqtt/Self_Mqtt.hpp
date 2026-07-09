#ifndef SELF_MQTT_H
#define SELF_MQTT_H
#include <Arduino.h>
#include<ArduinoJson.h>
#include "config.hpp"
#define BYTE_MOD 127
#define HEARTBEAT 60

typedef struct Mqtt_Key{
	char *client_id;
	char *user_name;
	char *password;
	uint32_t heartbeat;
}Mqtt_Key;
typedef enum DataType{
	TYPE_INT,
	TYPE_CHAR,
	TYPE_FLOAT
}DataType;
typedef struct Mqtt_Msg{
	uint16_t len;
	uint8_t buf[MQTT_TX_BUF_SIZE];
}Mqtt_Msg;
typedef struct MQ_Kvpair{
	char *key;
	DataType datatype;
	union{
		int i_val;
		float f_val;
		char *c_val;
	}value;
}MQ_Kvpair;
typedef struct Mqtt_PublishMsg{
	uint8_t payload_buf[PAYLOAD_SIZE];
	uint8_t topic_buf[TOPIC_SIZE];
	uint16_t payload_size;//TCP通信最长1600,16次方足够
	uint16_t topic_size;
}Mqtt_PublishMsg;
void Create_Mqtt_Key(Mqtt_Key *key,char * cilen_id,char* username,char *password,uint32_t heartbeat=HEARTBEAT);
uint32_t build_MqttCon(Mqtt_Msg *msg,Mqtt_Key *key);
int Payload_Create(char *payload,size_t payload_len,MQ_Kvpair *msg,uint16_t count);
int build_MqttPublish(Mqtt_Msg *msg,Mqtt_PublishMsg *info);
int Subscription_Create(Mqtt_Msg *msg,uint8_t *topic,uint16_t topic_len);
extern Mqtt_Msg mqtt_msg;
extern Mqtt_PublishMsg publish_msg;
static inline int Topic_Create(char *topic,uint16_t buf_size,Mqtt_Key *key){
	return snprintf(topic,buf_size-1,"$sys/%s/%s/thing/property/post",key->user_name,key->client_id);
}
//订阅主题创建
static inline int Subscription_Topic_Create(char *topic,uint16_t buf_size,Mqtt_Key *key){
	return snprintf(topic,buf_size-1,"$sys/%s/%s/thing/property/set",key->user_name,key->client_id);
}
static inline int reply_Topic_Create(char *topic,uint16_t buf_size,Mqtt_Key *key){//回复主题创建
	return snprintf(topic,buf_size-1,"$sys/%s/%s/thing/property/set_reply",key->user_name,key->client_id);	
}
#endif