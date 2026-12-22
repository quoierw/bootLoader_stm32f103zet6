#ifndef __AT24C02_H
#define __AT24C02_H

#include "../IIC/iic_software.h"
#include "main.h"
#define AT24C02_IIC_ADDRESS  0xA0
#define AT24C02_PAGESIZE    8
void AT24C02_Init(void);

void AT24C02_WriteByte(uint8_t reg, uint8_t data);

void AT24C02_ReadByte(uint8_t reg, uint16_t datalen, uint8_t* data);

void AT24C02_BufferWrite(uint8_t reg, uint16_t numToWrite, uint8_t* data);

void AT24C02_ReadOTAInfo(void);

void AT24C02_WriteOTAInfo(void);

#endif