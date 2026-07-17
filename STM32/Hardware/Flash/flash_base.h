#ifndef FLASH_BASE_H
#define FLASH_BASE_H
#include "flash_config.h"
#include "spi_base.h"
// 把这个页面编号换成这个地址
#define PAGE_TO_ADDR(page) ((uint32_t)(page) << 8)
// 把这个地址换成这个页面编号
#define ADDR_TO_PAGE(addr) ((uint16_t)((addr) >> 8))
// 操作的内存等级
typedef enum {
  PAGE,    // 页
  SECTOR,  // 扇区
  BLOCK32, // 32kb的块
  BLOCK64, // 64KB的快
  ALL
} Mem_Level;
// flash初始化
void Flash_Init(Spi_Device *device);
System_Error_t Flash_ReadData(Spi_Device *spi, uint32_t addr, uint8_t *data,
                              uint32_t len);
System_Error_t Flash_Write_Sector(Spi_Device *spi, uint32_t addr, uint8_t *data,
                                  uint32_t len);
void Flash_Erase_Memory(Spi_Device *spi, uint32_t addr, Mem_Level level);
static inline void Flash_Write_Addr(Spi_Device *spi, uint32_t addr) {
  Spi_RW(spi, (addr >> 16) & 0xFF);
  Spi_RW(spi, (addr >> 8) & 0xFF);
  Spi_RW(spi, (addr) & 0xFF);
}
static inline uint8_t ReadSR1(Spi_Device *spi) {
  Spi_Cs_Low(spi);
  Spi_RW(spi, READ_R1);
  uint8_t val = Spi_RW(spi, READ_MASK);
  Spi_Cs_Hight(spi);
  return val;
}
static inline void Flash_WaitBusy(Spi_Device *spi) {
  while (ReadSR1(spi) & WAIT_BUYS_MASK)
    ; // 写等待
}
int Flash_Is_Busy(Spi_Device *spi)
{
    return (ReadSR1(spi) & 0x01U) != 0U;
}

static inline void Flash_Write_Enable(Spi_Device *spi) {
  Spi_Cs_Low(spi);
  Spi_RW(spi, WRITE_ENABLE);
  Spi_Cs_Hight(spi);
}
int Flash_Erase_Start(Spi_Device *spi, uint32_t addr, Mem_Level level);

#endif