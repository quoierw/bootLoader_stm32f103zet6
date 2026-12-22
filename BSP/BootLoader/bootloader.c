#include "main.h"

load_typedef ResetHandler;
void load(uint32_t addr);
void branch_info(void)
{
    AT24C02_ReadOTAInfo();
    if(ota_instacne.flag == OTA_FLAG)
    {
        printfu1("ota flag can updated!!! \r\n");
        bootloaderflag |= OTA_UPDATE_FLAG;
        updata_instance.W25Q64_blockNB = 0;
    }
    else
    {
		
        printfu1("ota switch to A Sector \r\n");
		load(STM32_A_PAGE_STARTADD);
    }
}   

__asm void MSR_SP(uint32_t x)
{
    msr msp, r0
    BX r14
}

void load(uint32_t addr)
{
    if((*((uint32_t *)addr) >= 0x20000000) && (*((uint32_t *)addr) < 0x20010000))
    {
        MSR_SP(*((uint32_t *)addr));
        ResetHandler = (load_typedef)(*(uint32_t *)(addr + 4UL));
        ResetHandler();
    }
}

