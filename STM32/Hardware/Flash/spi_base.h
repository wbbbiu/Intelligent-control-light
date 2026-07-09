#ifndef SPI_BASE_H
#define SPI_BASE_H
#include "base.h"

typedef struct Spi_Config {
    Gpio_Base cs;      // cs引脚控制帧开始和结束
    Gpio_Base sck;     // 时钟共享
    Gpio_Base Mosi;    // 输出
    Gpio_Base Miso;    // 输入
    SPI_TypeDef* spi;  // 使用的spi
} Spi_Config;
typedef struct Spi_Device {
    Gpio_Base cs;      // cs引脚控制帧开始和结束
    Gpio_Base sck;     // 时钟共享
    Gpio_Base Mosi;    // 输出
    Gpio_Base Miso;    // 输入
    SPI_TypeDef* spi;  // 使用的spi
} Spi_Device;
// 初始化这个Spi
void Spi_Init(Spi_Device* Spi, Spi_Config* config);
void Spi_Config_Load(Spi_Config* config);
// spi读写
uint8_t Spi_RW(Spi_Device* device, uint8_t data);
void Spi_Cs_Low(Spi_Device* spi);
void Spi_Cs_Hight(Spi_Device* spi);
// spi时钟初始化
void Spi_Clock_Init(SPI_TypeDef* spi);
#endif