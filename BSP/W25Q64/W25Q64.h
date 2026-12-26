#ifndef __W25Q64_H
#define __W25Q64_H

#include "spi.h"
#define W25Q64_PAGESIZE 256
#define W25Q64_BLOCKSIZE (64UL * 1024UL)
void W25Q64_Init(void);

void W25Q64_WaitBusy(void);

void W25Q64_WriteEnable(void);

void W25Q64_Erase64KB(uint8_t blockNB);

void W25Q64_PageProgram(uint8_t *wdata, uint16_t datalen , uint16_t num);

void W25Q64_ReadData(uint8_t *rdata, uint32_t datalen , uint32_t address);

void W25Q64_Read_JEDEC_ID(uint8_t *MF, uint16_t *ID);

void W25Q64_BufferWrite(uint32_t reg, uint32_t numToWrite, uint8_t* data);

#endif
