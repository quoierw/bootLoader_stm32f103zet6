#include "main.h"

void load(uint32_t addr);
void bootloader_clear(void);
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
    uint32_t offset;
    uint32_t length;
    uint32_t capacity;
    uint8_t expected;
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
            memset(updata_instance.arry, 0xFF, sizeof(updata_instance.arry));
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
            if((uint8_t)(data[1] ^ data[2]) != 0xFF ||
               ((uint16_t)data[131] << 8 | data[132]) != xmodeCRC(&data[3], 128))
            {
                printfu1("\x15");
                return;
            }

            bootloaderflag &= ~OTA_XMODEC_FLAG;
            expected = (uint8_t)(updata_instance.xmode_number + 1);
            /* A lost ACK must not append the retransmitted packet twice. */
            if(updata_instance.xmode_number != 0 &&
               data[1] == (uint8_t)updata_instance.xmode_number)
            {
                printfu1("\x06");
                return;
            }
            if(data[1] != expected)
            {
                printfu1("\x15");
                return;
            }

            capacity = (bootloaderflag & OTA_FLASH_XMODEC_FLAG) ?
                       W25Q64_BLOCKSIZE : (STM32_A_PAGE_NUM) * STM32_PAGE_SIZE;
            if(updata_instance.xmode_number >= capacity / 128)
            {
                printfu1("\x18\x18");
                bootloaderflag &= ~(OTA_XMODEC_FLAG | OTA_XMODED_FLAG | OTA_FLASH_XMODEC_FLAG);
                printfu1("\r\n固件超过目标区域容量,下载已取消\r\n");
                bootloader_cmdInfo();
                return;
            }

            offset = (updata_instance.xmode_number * 128) % STM32_PAGE_SIZE;
            if(offset == 0)
            {
                memset(updata_instance.arry, 0xFF, sizeof(updata_instance.arry));
            }
            memcpy(&updata_instance.arry[offset], &data[3], 128);
            updata_instance.xmode_number++;
            if((updata_instance.xmode_number % (STM32_PAGE_SIZE / 128)) == 0)
            {
                offset = updata_instance.xmode_number * 128 - STM32_PAGE_SIZE;
                if(bootloaderflag & OTA_FLASH_XMODEC_FLAG)
                {
                    W25Q64_BufferWrite(updata_instance.W25Q64_blockNB * W25Q64_BLOCKSIZE + offset,
                                       STM32_PAGE_SIZE, updata_instance.arry);
                }
                else
                {
                    STM32_WriteFlash(STM32_A_PAGE_STARTADD + offset,
                                     (uint32_t *)updata_instance.arry, STM32_PAGE_SIZE);
                }
            }
            printfu1("\x06");
        }
        else if(1 == datalen && 0x04 == data[0])
        {
            length = updata_instance.xmode_number * 128;
            if(length == 0)
            {
                printfu1("\x18\x18");
                bootloaderflag &= ~(OTA_XMODEC_FLAG | OTA_XMODED_FLAG | OTA_FLASH_XMODEC_FLAG);
                printfu1("\r\n未收到固件数据\r\n");
                bootloader_cmdInfo();
                return;
            }
            offset = length - length % STM32_PAGE_SIZE;
            if(length % STM32_PAGE_SIZE != 0)
            {
                if(bootloaderflag & OTA_FLASH_XMODEC_FLAG)
                {
                    W25Q64_BufferWrite(updata_instance.W25Q64_blockNB * W25Q64_BLOCKSIZE + offset,
                                       length % STM32_PAGE_SIZE, updata_instance.arry);
                }
                else
                {
                    STM32_WriteFlash(STM32_A_PAGE_STARTADD + offset,
                                     (uint32_t *)updata_instance.arry, length % STM32_PAGE_SIZE);
                }
            }
            if(bootloaderflag & OTA_FLASH_XMODEC_FLAG)
            {
                /* Commit length for BOTH whole-page and partial-page images. */
                ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] = length;
                AT24C02_WriteOTAInfo();
                bootloaderflag &= ~(OTA_XMODEC_FLAG | OTA_XMODED_FLAG | OTA_FLASH_XMODEC_FLAG);
                printfu1("\x06");
                printfu1("向外部FLASH第%d块编号下载程序, 烧录成功, 长度%d字节\r\n",
                         updata_instance.W25Q64_blockNB, length);
                bootloader_cmdInfo();
                return;
            }
            bootloaderflag &= ~(OTA_XMODEC_FLAG | OTA_XMODED_FLAG);
            printfu1("\x06");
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
                /* An interrupted replacement must not retain the old length. */
                AT24C02_WriteOTAInfo();
                memset(updata_instance.arry, 0xFF, sizeof(updata_instance.arry));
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


static uint8_t bootloader_vector_valid(uint8_t *vector, uint32_t length)
{
    uint32_t stack;
    uint32_t entry;
    if(length < 8)
    {
        return 0;
    }
    memcpy(&stack, vector, sizeof(stack));
    memcpy(&entry, vector + 4, sizeof(entry));
    /* The initial empty stack may equal the top of the 64KB SRAM. */
    return stack > 0x20000000UL && stack <= 0x20010000UL &&
           (stack & 7UL) == 0 && (entry & 1UL) != 0 &&
           (entry & ~1UL) >= STM32_A_PAGE_STARTADD &&
           (entry & ~1UL) < STM32_A_PAGE_STARTADD + length;
}

void bootloader_update(void)
{
    uint32_t block = updata_instance.W25Q64_blockNB;
    uint32_t length;
    uint32_t offset;
    uint32_t count;

    bootloaderflag &= ~OTA_UPDATE_FLAG;
    if(block > 9)
    {
        printfu1("外部FLASH块编号错误\r\n");
        return;
    }
    length = ota_instacne.Firm_num[block];
    printfu1("W25Q64blockNB = %d, datalen = %d \r\n", block, length);
    if(length < 8 || length > W25Q64_BLOCKSIZE ||
       length > (STM32_A_PAGE_NUM) * STM32_PAGE_SIZE || (length % 4) != 0)
    {
        printfu1("固件长度无效,请重新使用[5]下载\r\n");
        bootloader_cmdInfo();
        return;
    }

    W25Q64_ReadData(updata_instance.arry, 8, block * W25Q64_BLOCKSIZE);
    if(!bootloader_vector_valid(updata_instance.arry, length))
    {
        printfu1("固件向量表无效,应用必须链接到0x%08X\r\n", STM32_A_PAGE_STARTADD);
        bootloader_cmdInfo();
        return;
    }

    STM32_EraseFlash(STM32_A_START_PAGE_NUM, STM32_A_PAGE_NUM);
    for(offset = 0; offset < length; offset += count)
    {
        count = length - offset;
        if(count > STM32_PAGE_SIZE)
        {
            count = STM32_PAGE_SIZE;
        }
        W25Q64_ReadData(updata_instance.arry, count, block * W25Q64_BLOCKSIZE + offset);
        STM32_WriteFlash(STM32_A_PAGE_STARTADD + offset, (uint32_t *)updata_instance.arry, count);
        if(memcmp((void *)(STM32_A_PAGE_STARTADD + offset), updata_instance.arry, count) != 0)
        {
            printfu1("A区写入校验失败,偏移0x%08X,请重新执行[6]\r\n", offset);
            bootloader_cmdInfo();
            return;
        }
    }
    if(block == 0)
    {
        ota_instacne.flag = 0;
        AT24C02_WriteOTAInfo();
    }
    printfu1("A区烧录并校验成功,正在重启\r\n");
    NVIC_SystemReset();
}

/* Do not return to a C stack frame after replacing MSP. */
__asm void bootloader_jump(uint32_t stack, uint32_t entry)
{
    mov r2, #0
    msr control, r2
    isb
    msr msp, r0
    dsb
    isb
    cpsie i
    bx r1
}

void load(uint32_t addr)
{
    uint32_t stack;
    uint32_t entry;
    if(!bootloader_vector_valid((uint8_t *)addr, (STM32_A_PAGE_NUM) * STM32_PAGE_SIZE))
    {
        printfu1("ota switch to A Sector failed: invalid vector table\r\n");
        return;
    }
    stack = *(uint32_t *)addr;
    entry = *(uint32_t *)(addr + 4UL);
    bootloader_clear();
    SCB->VTOR = addr;
    __DSB();
    __ISB();
    bootloader_jump(stack, entry);
}

void bootloader_clear(void)
{
    uint32_t i;
    __disable_irq();
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL = 0;
    USART_ITConfig(USART1, USART_IT_IDLE, DISABLE);
    USART_DMACmd(USART1, USART_DMAReq_Rx, DISABLE);
    DMA_Cmd(DMA1_Channel5, DISABLE);
    DMA_DeInit(DMA1_Channel5);
    USART_DeInit(USART1);
    SPI_I2S_DeInit(SPI1);
    for(i = 0; i < 8; i++)
    {
        NVIC->ICER[i] = 0xFFFFFFFFUL;
        NVIC->ICPR[i] = 0xFFFFFFFFUL;
    }
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;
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
