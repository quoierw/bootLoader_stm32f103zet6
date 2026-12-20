#include "flash.h"

void STM32_EraseFlash(uint16_t start, uint16_t num)
{
    uint16_t i = 0;
    FLASH_Unlock();
    for(i = 0; i < num; i++)
    {
        FLASH_ErasePage(0x08000000 + start * 2048 + i * 2048);
    }
    FLASH_Lock();
}

void STM32_WriteFlash(uint32_t addr, uint32_t *wdata, uint32_t wbnum)
{
    uint16_t i = 0;
    FLASH_Unlock();
    while(wbnum)
    {
        FLASH_ProgramWord(addr, *wdata);
        wdata++;
        wbnum-=4;
        addr+=4;
    }
    FLASH_Lock();
}