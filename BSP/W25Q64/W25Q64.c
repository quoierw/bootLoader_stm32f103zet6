#include "W25Q64.h"

void W25Q64_Init(void)
{
    spi_init();
}

void W25Q64_WaitBusy(void)
{
    uint8_t ret = 0;
    SPI_CS(SPI_ENABLE);
    spi_swapbyte(0x05);
    do{
        ret = spi_swapbyte(SPI_DUMMPYBYTE);
    }while(ret & 0x01);
    SPI_CS(SPI_DISABLE);
}

void W25Q64_WriteEnable(void)
{
    SPI_CS(SPI_ENABLE);
    spi_swapbyte(0x06);
    SPI_CS(SPI_DISABLE);
}

void W25Q64_Erase64KB(uint8_t blockNB)
{
    uint8_t dataArry[4];
    uint32_t address = blockNB * 1024 * 64;
    dataArry[0] = 0xD8;
    dataArry[1] = address >> 16;
    dataArry[2] = address >> 8;
    dataArry[3] = address;
    W25Q64_WaitBusy();
    W25Q64_WriteEnable();
    SPI_CS(SPI_ENABLE);
    spi_write(dataArry, 4);
    SPI_CS(SPI_DISABLE);
    W25Q64_WaitBusy();
}

void W25Q64_PageProgram(uint8_t *wdata, uint16_t datalen , uint16_t num)
{
    uint8_t dataArry[4];
    uint32_t address = num * 256;
    dataArry[0] = 0x02;
    dataArry[1] = address >> 16;
    dataArry[2] = address >> 8;
    dataArry[3] = address;
    W25Q64_WaitBusy();
    W25Q64_WriteEnable();
    SPI_CS(SPI_ENABLE);
    spi_write(dataArry, 4);
    spi_write(wdata, datalen);
    SPI_CS(SPI_DISABLE);
    W25Q64_WaitBusy();
}

void W25Q64_ReadData(uint8_t *rdata, uint32_t datalen , uint32_t address)
{
    uint8_t dataArry[4];
    dataArry[0] = 0x03;
    dataArry[1] = address >> 16;
    dataArry[2] = address >> 8;
    dataArry[3] = address;
    W25Q64_WaitBusy();
    SPI_CS(SPI_ENABLE);
    spi_write(dataArry, 4);
    spi_read(rdata, datalen);
    SPI_CS(SPI_DISABLE);
}

void W25Q64_Read_JEDEC_ID(uint8_t *MF, uint16_t *ID)
{
    uint8_t rdata[3];
    SPI_CS(SPI_ENABLE);
    spi_swapbyte(0x9F);
    spi_read(rdata, 3);
    *MF = rdata[0];
    *ID = rdata[1] << 8;
    *ID |= rdata[2];
    SPI_CS(SPI_DISABLE);
}