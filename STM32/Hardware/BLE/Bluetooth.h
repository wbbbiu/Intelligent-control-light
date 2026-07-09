#ifndef __BLUETOOTH_H__
#define __BLUETOOTH_H__
#include "IoT_Protocol.h"
// 蓝牙初始化,进行蓝牙的串口,DMA,中断初始化
void Bluetooth_Init();
// 蓝牙帧处理函数,用于处理蓝牙收到的帧,根据指令类型进行处理
void BLE_Frame_Handler(IoT_Protocol_Frame_t* frame);
#endif