#ifndef __FLASH_H
#define __FLASH_H

#include "stm32f10x.h"

void STM32_EraseFlash(uint16_t start, uint16_t num);

void STM32_WriteFlash(uint32_t addr, uint32_t *wdata, uint32_t wbnum);

#endif