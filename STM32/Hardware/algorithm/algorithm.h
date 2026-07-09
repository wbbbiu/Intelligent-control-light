#ifndef __ALGORITHM_H__
#define __ALGORITHM_H__
#include "stm32f4xx.h"
void u16_merge_sort(uint16_t* a, int l, int r);
// 校验和函数
uint16_t CRC16_Calculate(uint8_t* data, uint16_t len);
#endif