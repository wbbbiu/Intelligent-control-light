#ifndef SPI_CONFIG_H
#define SPI_CONFIG_H
#include "stm32f4xx.h"
// spi引脚配置
// cs引脚
#define SPI_CS_PORT GPIOB
#define SPI_CS_PIN GPIO_Pin_12
// mosi引脚
#define SPI_OUT_PORT GPIOB
#define SPI_OUT_PIN GPIO_Pin_5
// sck引脚
#define SPI_SCK_PORT GPIOB
#define SPI_SCK_PIN GPIO_Pin_3
// miso引脚
#define SPI_IN_PORT GPIOB
#define SPI_IN_PIN GPIO_Pin_4
// spi引脚配置
#define SPI SPI1

#endif