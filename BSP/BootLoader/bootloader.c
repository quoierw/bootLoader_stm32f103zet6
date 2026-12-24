#include "main.h"

load_typedef ResetHandler;
void load(uint32_t addr);
uint8_t bootloader_infer(uint8_t xms);

void branch_info(void)
{
    if(bootloader_infer(20) == 1)
    {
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
    printfu1("进入bootloader命令行\r\n");
    bootloader_cmdInfo();
    
}   

uint8_t bootloader_infer(uint8_t xms)
{
    uint8_t i = 0;
    printfu1("请在%d秒内输入w进入bootloader命令行\r\n", xms / 10);
    while (xms--)
    {
        delay_ms(100);
        if((ring.in != ring.out) && (ring.out->end - ring.out->start + 1) == 1)
        {
            if(*(ring.out->end) == 'w')
            {
                return 0;
            }
			ring.out++;
			if(ring.out == ring.end)
			{
				ring.out = &ring.buffer[0];
			}
        }
    }
    return 1;
}

void bootloader_cmdInfo(void)
{
    printfu1("\r\n");
    printfu1("[1]擦除A区\r\n");
    printfu1("[2] 串口IAP下载A区程序\r\n");
    printfu1("[3]设置OTA版本号\r\n");
    printfu1("[4]查询OTA版本号\r\n");
    printfu1("[5]向外部FLASH下载程序\r\n");
    printfu1("[6]使用外部flash内程序\r\n");
    printfu1("[7]重启\r\n");
}

void bootloader_switch(uint8_t *data, uint16_t datalen)
{
    if((1 == datalen) && '1' == data[0]){
        
        STM32_EraseFlash(STM32_A_START_PAGE_NUM, STM32_A_PAGE_NUM);
        printfu1("成功擦除A区\r\n");
    }
    else if((1 == datalen) && '7' == data[0]){
        printfu1("正在重启\r\n");
		RCC->CSR |= (1U << 24);  // 清除此前的复位标志
		__DSB();
        NVIC_SystemReset(); 
    }
    else
    {
        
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
    else
    {
        printfu1("ota switch to A Sector failed \r\n");

    }
}

