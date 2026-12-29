#include "main.h"

load_typedef ResetHandler;
void load(uint32_t addr);
uint8_t bootloader_infer(uint8_t xms);
void bootloader_cmdInfo(void);

void branch_info(void)
{
    AT24C02_ReadOTAInfo();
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
    printfu1("\r\n进入bootloader命令行\r\n");
    bootloader_cmdInfo();
    
}   

uint8_t bootloader_infer(uint8_t xms)
{
    uint8_t i = 0;
    printfu1("\r\n请在%d秒内输入w进入bootloader命令行\r\n", xms / 10);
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
    printfu1("[2]串口IAP下载A区程序\r\n");
    printfu1("[3]设置OTA版本号\r\n");
    printfu1("[4]查询OTA版本号\r\n");
    printfu1("[5]向外部FLASH下载程序\r\n");
    printfu1("[6]烧录flash程序到A区\r\n");
    printfu1("[7]重启\r\n");
}

void bootloader_switch(uint8_t *data, uint16_t datalen)
{
    uint16_t i = 0;
    uint16_t temp = 0;
    if(0 == bootloaderflag){
        if((1 == datalen) && '1' == data[0]){
            printfu1("正在擦除A区\r\n");
            STM32_EraseFlash(STM32_A_START_PAGE_NUM, STM32_A_PAGE_NUM);
            printfu1("成功擦除A区\r\n");
            printfu1("\r\n进入bootloader命令行\r\n");
            bootloader_cmdInfo();
        }
        else if((1 == datalen) && '2' == data[0]){
            bootloaderflag |= OTA_XMODEC_FLAG | OTA_XMODED_FLAG;
            updata_instance.xmode_timeout = 0;
            updata_instance.xmode_number = 0;
            printfu1("串口IAP清除A区程序\r\n");
            STM32_EraseFlash(STM32_A_START_PAGE_NUM, STM32_A_PAGE_NUM);
            printfu1("请通过Xmodem协议,串口IAP下载A区程序,请使用bin格式文件\r\n");
        }
        else if((1 == datalen) && '3' == data[0]){
            bootloaderflag |= OTA_VERSION_SET_FLAG;
            printfu1("设置OTA版本号\r\n");
        }
        else if((1 == datalen) && '4' == data[0]){
            AT24C02_ReadOTAInfo();
            printfu1("OTA版本号为:\r\n");
            printfu1("%s\r\n", ota_instacne.OTA_Version);
            printfu1("\r\n进入bootloader命令行\r\n");
            bootloader_cmdInfo();
        }
        else if((1 == datalen) && '5' == data[0]){
            bootloaderflag |= OTA_FLASH_FLAG;
            printfu1("向外部FLASH下载程序,输入需要使用的块编号(1-9):\r\n");
        }
        else if((1 == datalen) && '6' == data[0]){
            printfu1("烧录flash程序到A区,输入需要使用的块编号(1-9):\r\n");
            bootloaderflag |= OTA_FLASH_PROGRAMMING_FLAG;
        }
        else if((1 == datalen) && '7' == data[0]){
            printfu1("正在重启\r\n");
            NVIC_SystemReset();
        }
        else{
            return;
        }
    }
    else if(bootloaderflag & OTA_XMODED_FLAG)
    {
        if(133 == datalen && 0x01 == data[0])
        {
            bootloaderflag &= ~OTA_XMODEC_FLAG;
            if(((uint16_t)data[131] << 8 | data[132]) == xmodeCRC(&data[3], 128))
            {
                updata_instance.xmode_number++;
                memcpy(&updata_instance.arry[((updata_instance.xmode_number - 1) % (STM32_PAGE_SIZE / 128)) * 128], &data[3], 128);
                if((updata_instance.xmode_number % (STM32_PAGE_SIZE / 128)) == 0)
                {
                    if(bootloaderflag & OTA_FLASH_XMODEC_FLAG)
                    {
                        for(i = 0; i < STM32_PAGE_SIZE / 256; i++)
                        {
                            W25Q64_PageProgram(&updata_instance.arry[i * 256], 256,  (((updata_instance.xmode_number / (STM32_PAGE_SIZE / 128)) - 1) * (STM32_PAGE_SIZE / 256) + i) + updata_instance.W25Q64_blockNB * 64 * 4);
                        }
                    }
                    else
                    {
                        STM32_WriteFlash(STM32_A_PAGE_STARTADD + (updata_instance.xmode_number / (STM32_PAGE_SIZE / 128) - 1) * 2048, (uint32_t *)updata_instance.arry, STM32_PAGE_SIZE);
                    }
                }
                printfu1("\x06");
            }
            else
            {
                printfu1("\x15");
            }
        }
        else if(1 == datalen && 0x04 == data[0])
        {
            printfu1("\x06");
            if((updata_instance.xmode_number % (STM32_PAGE_SIZE / 128)) != 0)
            {
                    if(bootloaderflag & OTA_FLASH_XMODEC_FLAG)
                    {
                        W25Q64_BufferWrite(updata_instance.W25Q64_blockNB * 64UL * 1024UL + (updata_instance.xmode_number / (STM32_PAGE_SIZE / 128)) * 2048, (updata_instance.xmode_number % (STM32_PAGE_SIZE / 128)) * 128, updata_instance.arry);
                        bootloaderflag &= ~(OTA_FLASH_XMODEC_FLAG | OTA_XMODED_FLAG);
                        ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] = updata_instance.xmode_number * 128;
                        AT24C02_WriteOTAInfo();
                        printfu1("向外部FLASH第%d块编号下载程序, 烧录成功\r\n", updata_instance.W25Q64_blockNB);
                        printfu1("\r\n进入bootloader命令行\r\n");
                        bootloader_cmdInfo();
                        return;
                    }
                    else
                    {
                        STM32_WriteFlash(STM32_A_PAGE_STARTADD + ((updata_instance.xmode_number / (STM32_PAGE_SIZE / 128))) * 2048, (uint32_t *)updata_instance.arry, (updata_instance.xmode_number % (STM32_PAGE_SIZE / 128)) * 128);
                    }
            }
            bootloaderflag &= ~OTA_XMODED_FLAG;
            printfu1("程序烧录完成,正在重启\r\n");
            NVIC_SystemReset(); 
        }
        else
        {
            return;
        }
    }
    else if(bootloaderflag & OTA_VERSION_SET_FLAG)
    {
        if(26 == datalen && 'V' == data[0])
        {
            if(sscanf(data, "VER-%d.%d.%d-%d/%d/%d-%d:%d", &temp, &temp, &temp, &temp, &temp, &temp, &temp, &temp) == 8)
            {
                memset(ota_instacne.OTA_Version, 0, sizeof(ota_instacne.OTA_Version));
                memcpy(ota_instacne.OTA_Version, data, 26);
                AT24C02_WriteOTAInfo();
                printfu1("设置成功\r\n");
                bootloaderflag &= ~OTA_VERSION_SET_FLAG;
                printfu1("\r\n进入bootloader命令行\r\n");
                bootloader_cmdInfo();
            }
            else
            {
                printfu1("版本号格式错误,请重新输入\r\n");
            }
        }
        else
        {
            printfu1("版本号长度错误\r\n");
        }
    }
    else if(bootloaderflag & OTA_FLASH_FLAG)
    {
        if(1 == datalen)
        {
            if(data[0] > 0x30 && data[0] < 0x3A)
            {
                bootloaderflag |= OTA_XMODEC_FLAG | OTA_XMODED_FLAG | OTA_FLASH_XMODEC_FLAG;
                updata_instance.W25Q64_blockNB = data[0] - 0x30;
                updata_instance.xmode_number = 0;
                updata_instance.xmode_timeout = 0;
                ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] = 0;
                W25Q64_Erase64KB(updata_instance.W25Q64_blockNB);
                printfu1("请通过Xmodem协议,向外部FLASH块第%d编号下载程序, 请使用bin格式文件\r\n",updata_instance.W25Q64_blockNB);
                bootloaderflag &= ~OTA_FLASH_FLAG;
            }
            else
            {
                printfu1("输入的块编号错误\r\n");
            }
        }
        else
        {
                printfu1("输入的块编号长度不对\r\n");
        }
    }
    else if(bootloaderflag & OTA_FLASH_PROGRAMMING_FLAG)
    {
        if(datalen == 1)
        {
            if(data[0] > 0x30 && data[0] < 0x3A)
            {
                bootloaderflag &= ~OTA_FLASH_PROGRAMMING_FLAG;
                bootloaderflag |= OTA_UPDATE_FLAG;
                updata_instance.W25Q64_blockNB = data[0] - 0x30;
            }
            else
            {
                printfu1("输入的块编号错误\r\n");
            }
        }
        else
        {
            printfu1("输入的块编号长度不对\r\n");
        }

    }
    else
    {
        return;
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


uint16_t xmodeCRC(uint8_t *data, uint16_t datalen)
{
    uint16_t crc = 0;
    uint16_t poly = 0x1021;
    uint16_t i = 0;
    uint16_t j = 0;
    for(i = 0; i < datalen; i++)
    {
        crc = (data[i] << 8) ^ crc;
        for(j = 0; j < 8; j++)
        {
            if(crc & 0x8000)
            {
                crc = (crc << 1) ^ poly;
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}
