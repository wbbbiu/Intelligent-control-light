#include "Self_Mqtt.hpp"
uint16_t packID=1;
Mqtt_Msg mqtt_msg={0};
Mqtt_PublishMsg publish_msg={0};
//计算这个负载内容长度
static inline uint32_t payload_calculate_len(uint16_t len,uint8_t *buf){
	int i=0;
	do{
		uint8_t now_val=len&BYTE_MOD;
		len=len/128;
		if(len>0){
			now_val|=128;
		}
		buf[i++]=now_val;
	}while(len);
	return i;
}
//将小端的整数转换成大端的字节流
static inline void pton(uint32_t val,uint8_t*buf,uint8_t len){
	for(int i=len-1;i>=0;i--){
		buf[i]=val&0xff;
		val>>=8;
	}
}
//发布主题创建

//链表信息初始化
void Create_Mqtt_Key(Mqtt_Key *key,char * cilen_id,char* username,char *password,uint32_t heartbeat){
	key->client_id=cilen_id;
	key->password=password;
	key->user_name=username;
	key->heartbeat=heartbeat;
}
/*
连接报文创建
报文格式:报文类型|剩余长度|协议名长度(2字节)|协议名|协议版本|连接标志|心跳时间|客户端ID长度|客户端ID|用户名长度|用户名|密码长度|密码
*/
uint32_t build_MqttCon(Mqtt_Msg *msg,Mqtt_Key *key){
	int index=0;
	msg->buf[index++]=0x10;//报文类型
	uint8_t *payload=&msg->buf[index+4];//从预留四个字节的剩余长度位置开始写
	int p_i=0;
	pton(4,payload+p_i,2);//协议名长度
	p_i+=2;
	payload[p_i++]='M',payload[p_i++]='Q',payload[p_i++]='T',payload[p_i++]='T';//协议名
	payload[p_i++]=0x04;//协议版本
	payload[p_i++]=0xc2;//协议连接标志11000010,包含用户和密码,
	pton(key->heartbeat,&payload[p_i],2);//心跳时间
	p_i+=2;
	uint16_t cilent_len=strlen(key->client_id);
	pton(cilent_len,&payload[p_i],2);//客户端ID长度
	p_i+=2;
	memcpy(&payload[p_i],key->client_id,cilent_len);
	p_i+=cilent_len;
	
	uint16_t username_len=strlen(key->user_name);
	pton(username_len,&payload[p_i],2);//用户名长度
	p_i+=2;
	memcpy(&payload[p_i],key->user_name,username_len);
	p_i+=username_len;
	
	uint16_t password_len=strlen(key->password);
	pton(password_len,&payload[p_i],2);//密码长度
	p_i+=2;
	memcpy(&payload[p_i],key->password,password_len);
	p_i+=password_len;
	
	uint8_t len_bytes[4];
	printf("%d\n",p_i);
	int ret=payload_calculate_len(p_i,len_bytes);
	for(int i=0;i<ret;i++){
		msg->buf[index++]=len_bytes[i];//插入可变的剩余长度的
	}
	memcpy(&msg->buf[index],payload,p_i);
	index+=p_i;
	msg->len=index;
	return index;
}
//订阅报文创建
int Subscription_Create(Mqtt_Msg *msg,uint8_t *topic,uint16_t topic_len){
	uint16_t index=0;
	msg->buf[index++]=0x82;//报文类型
	uint8_t remain_bytes[4];
	Serial.printf("sub=%d\n",5+topic_len);
	uint8_t remain_len=payload_calculate_len(2+2+topic_len+1,remain_bytes);//剩余长度
	for(int i=0;i<remain_len;i++){
		msg->buf[index++]=remain_bytes[i];
	}
	pton(packID++,msg->buf+index,2);
	index+=2;
	pton(topic_len,msg->buf+index,2);
	index+=2;
	memcpy(msg->buf+index,topic,topic_len);
	index+=topic_len;
	msg->buf[index++]=0x00;
	msg->len=index;
	return index;
}
/*
负载内容创建
payload 负载存储地址
msg 数据结构体 {数据名,数据类型,数据值}
count 数据个数
*/
int Payload_Create(char *payload,size_t payload_len,MQ_Kvpair *kvpairts,uint16_t count){
  JsonDocument doc;
  char num_str[10];
  snprintf(num_str,sizeof(num_str),"%d",packID++);
  doc["id"]=num_str;
  doc["version"]="1.0";
  JsonObject params=doc["params"].to<JsonObject>();
  for(int i=0;i<count;i++){
     switch (kvpairts[i].datatype) {
		case TYPE_INT:
		  params[kvpairts[i].key]=kvpairts[i].value.i_val;
		  break;
		case TYPE_FLOAT:
		  params[kvpairts[i].key]=kvpairts[i].value.f_val;
		  break;
		case TYPE_CHAR:
		  params[kvpairts[i].key]=kvpairts[i].value.c_val;
		  break;
		default:
		  break;
	 }
  }
  return (int)serializeJson(doc,payload,payload_len);
}
//发布报文创建
int build_MqttPublish(Mqtt_Msg *msg,Mqtt_PublishMsg *info){
	uint16_t index=0;
	msg->buf[index++]=0x30;//报文类型
	uint8_t payload_len[4];
	int ret=payload_calculate_len(info->payload_size+info->topic_size+2,payload_len);
	for(int i=0;i<ret;i++){
		msg->buf[index++]=payload_len[i];//插入可变的剩余长度的
	}
	pton(info->topic_size,&msg->buf[index],2);
	index+=2;
	memcpy(&msg->buf[index],info->topic_buf,info->topic_size);
	index+=info->topic_size;
	memcpy(&msg->buf[index],info->payload_buf,info->payload_size);
	index+=info->payload_size;
	msg->len=index;
	return index;
}
