#include "flash_base.h"
Spi_Config flash_spi_config;
static inline void Flash_Write_S1(Spi_Device* spi, uint8_t value) {
    Flash_Write_Enable(spi);
    Spi_Cs_Low(spi);
    Spi_RW(spi, 0x01);
    Spi_RW(spi, value);
    Spi_Cs_Hight(spi);
    Flash_WaitBusy(spi);
}
// 擦除这个发送擦除命令根据擦除等级
static inline void erase_memory(Spi_Device* spi, Mem_Level level) {
    switch (level) {
        case SECTOR:
            Spi_RW(spi, ERASE_SECTOR);
            break;
        case BLOCK32:
            Spi_RW(spi, ERASE_BLOCK32);
            break;
        case BLOCK64:
            Spi_RW(spi, ERASE_BLOCK64);
            break;
        case ALL:
            Spi_RW(spi, ERASE_ALL);
            break;
        default:
            Spi_RW(spi, ERASE_SECTOR);
            break;
    }
}
void Flash_Init(Spi_Device* spi) {
    Spi_Config_Load(&flash_spi_config);
    Spi_Init(spi, &flash_spi_config);
    Spi_Clock_Init(spi->spi);       // 初始化spi
    GPIO_Clock_Init(spi->cs.port);  // 初始化gpio
    GPIO_Clock_Init(spi->Mosi.port);
    GPIO_Clock_Init(spi->Miso.port);
    GPIO_Clock_Init(spi->sck.port);
    GPIO_AFOut_Init(&spi->Miso, GPIO_AF_SPI1);  // 设置gpio复用
    GPIO_AFOut_Init(&spi->Mosi, GPIO_AF_SPI1);
    GPIO_AFOut_Init(&spi->sck, GPIO_AF_SPI1);
    GPIO_Out_Init(&spi->cs, 1);  // cs是我们控制的
    SPI_InitTypeDef INIT;
    // 分频设置
    INIT.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_2;
    // 设置这个边沿
    INIT.SPI_CPHA = SPI_CPHA_1Edge;
    // 空闲状态时钟电平
    INIT.SPI_CPOL = SPI_CPOL_Low;
    INIT.SPI_CRCPolynomial = 0;           // 没有验证
    INIT.SPI_DataSize = SPI_DataSize_8b;  // 一个字节的长度沟通基本单位
    INIT.SPI_Direction = SPI_Direction_2Lines_FullDuplex;  // 方向是两根线读写
    INIT.SPI_FirstBit = SPI_FirstBit_MSB;                  // 高位先发
    INIT.SPI_Mode = SPI_Mode_Master;                       // 主机
    INIT.SPI_NSS = SPI_NSS_Soft;
    SPI_Init(spi->spi, &INIT);
    SPI_Cmd(spi->spi, ENABLE);
}
// flash的擦除
void Flash_Erase_Memory(Spi_Device* spi, uint32_t addr, Mem_Level level) {
    if (level == ALL) {  // 全擦除
        uint8_t sr = ReadSR1(spi);
        if (sr & 0x1C) {                      // BP2, BP1, BP0 位有保护
            Flash_Write_S1(spi, sr & ~0x1C);  // 清除写保护
        }
    }
    Flash_Write_Enable(spi);   // 写使能
    Spi_Cs_Low(spi);           // 拉低开始
    erase_memory(spi, level);  // 发送擦除指令
    if (level != ALL)          // 只有不是全擦除才提供地址
        Flash_Write_Addr(spi, addr);
    Spi_Cs_Hight(spi);
    Flash_WaitBusy(spi);  // 等待写结束
}
// 进行一个扇区编写
System_Error_t Flash_Write_Sector(Spi_Device* spi, uint32_t addr, uint8_t* data,
                                  uint32_t len) {
    uint32_t des_addr = addr + len - 1;  // 最终编写到那个地址
    uint8_t in_page_writing = 0;         // 第一次页需要初始化
    System_Error_t error = {.all = 0};
    if ((des_addr & 0xFFFFF000) !=
        (addr &
         0xFFFFF000)) {  // 如果就是最后这个写到的地址已经不在是这个扇区跨扇区了失败
        error.bits.module = MOD_FLASH;
        error.bits.errno = WDATA_LEN_LARGE;
        return error;
    }
    Flash_Erase_Memory(spi, addr, ERASE_SECTOR);
    while (addr <= des_addr) {  // 一直写到这个地址
        if (!in_page_writing) {  // 第一只或者说00全0的页地址是新的需要使能,拉低从新开始
            Flash_Write_Enable(spi);
            Spi_Cs_Low(spi);
            Spi_RW(spi, WRITE_DATA);
            Flash_Write_Addr(spi, addr);
            in_page_writing = 1;
        }
        Spi_RW(spi, *data++);  // 写入数据
        if (((addr & 0xFF) == 0xFF) &&
            in_page_writing) {    // FF页内地址的最后一个这个写完就是新的页
            Spi_Cs_Hight(spi);    // 关闭
            Flash_WaitBusy(spi);  // 等待
            in_page_writing = 0;
        }
        addr++;
    }
    if (in_page_writing) {  // 最后特判一下如果没有关闭就手动关闭
        Spi_Cs_Hight(spi);
        Flash_WaitBusy(spi);
    }
    return error;
}
System_Error_t Flash_ReadData(Spi_Device* spi, uint32_t addr, uint8_t* data,
                              uint32_t len) {
    System_Error_t error = {.all = 0};
    Spi_Cs_Low(spi);
    Spi_RW(spi, READ_DATA);
    Flash_Write_Addr(spi, addr);
    for (int i = 0; i < (int)len; i++) {
        data[i] = Spi_RW(spi, READ_MASK);
    }
    Spi_Cs_Hight(spi);
    return error;
}