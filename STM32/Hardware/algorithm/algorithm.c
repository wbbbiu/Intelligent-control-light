#include "algorithm/algorithm.h"

#include <string.h>

#include "stdlib.h"

void u16_merge(uint16_t* a, int l, int middle, int r) {
    uint16_t* temp = (uint16_t*)malloc(sizeof(uint16_t) * ((r - l) + 2));
    int i = l, j = middle + 1, index = 0;
    while (i <= middle && j <= r) {
        if (a[i] < a[j]) {
            temp[index++] = a[i++];
        } else {
            temp[index++] = a[j++];
        }
    }
    while (i <= middle) {
        temp[index++] = a[i++];
    }
    while (j <= r) {
        temp[index++] = a[j++];
    }
    for (int i = 0; i < index; i++) {
        a[l + i] = temp[i];
    }
    free(temp);
    temp = NULL;
}
void u16_merge_sort(uint16_t* a, int l, int r) {
    if (l >= r) {
        return;
    }
    int middle = (r - l) / 2 + l;
    u16_merge_sort(a, l, middle);
    u16_merge_sort(a, middle + 1, r);
    u16_merge(a, l, middle, r);
}
uint16_t CRC16_Calculate(uint8_t* data, uint16_t len) {
    uint16_t crc = 0xFFFF;
    for (int i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc >>= 1;
                crc ^= 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}