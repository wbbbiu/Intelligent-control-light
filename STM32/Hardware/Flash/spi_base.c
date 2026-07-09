#include "spi_base.h"

#include "spi_config.h"


// cs拉低开始
void Spi_Cs_Low(Spi_Device* spi) { GPIO_ResetBits(spi->cs.port, spi->cs.pin); }
// cs拉高结束
void Spi_Cs_Hight(Spi_Device* spi) { GPIO_SetBits(spi->cs.port, spi->cs.pin); }
void Spi_Config_Load(Spi_Config* config) {
    if (!config) return;
    config->spi = SPI;
    config->cs.port = SPI_CS_PORT;
    config->cs.pin = SPI_CS_PIN;
    config->sck.port = SPI_SCK_PORT;
    config->sck.pin = SPI_SCK_PIN;
    config->Miso.port = SPI_IN_PORT;
    config->Miso.pin = SPI_IN_PIN;
    config->Mosi.port = SPI_OUT_PORT;
    config->Mosi.pin = SPI_OUT_PIN;
}
// 初始化这个Spi
void Spi_Init(Spi_Device* Spi, Spi_Config* config) {
    if (!Spi || !config) return;
    Spi->cs = config->cs;
    Spi->sck = config->sck;
    Spi->Miso = config->Miso;
    Spi->Mosi = config->Mosi;
    Spi->spi = config->spi;
}

void Spi_Clock_Init(SPI_TypeDef* spi) {
    switch ((uint32_t)spi) {
        case (uint32_t)SPI1:
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);
            break;
        case (uint32_t)SPI2:
            RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);
            break;
        case (uint32_t)SPI3:
            RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI3, ENABLE);
            break;
        case (uint32_t)SPI4:
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI4, ENABLE);
            break;
        case (uint32_t)SPI5:
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI5, ENABLE);
            break;
        case (uint32_t)SPI6:
            RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI6, ENABLE);
            break;
        default:
            break;
    }
}

uint8_t Spi_RW(Spi_Device* device, uint8_t data) {
    while (SPI_GetFlagStatus(device->spi, SPI_FLAG_TXE) == RESET);
    SPI_SendData(device->spi, data);
    while (SPI_GetFlagStatus(device->spi, SPI_FLAG_RXNE) == RESET);
    uint8_t ret = SPI_ReceiveData(device->spi);
    return ret;
}
