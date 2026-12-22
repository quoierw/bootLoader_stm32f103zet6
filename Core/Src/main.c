#include "main.h"
uint32_t bootloaderflag;
OTAInfo_TypeDef ota_instacne;
UpdateDat_Typedef updata_instance;
uint8_t recArray[256];
int main(void)
{
	usart_init(921600);
    AT24C02_Init();
    W25Q64_Init();
	uint32_t i = 0;

    printfu1("start\r\n");

    branch_info();
    
	printfu1("\r\n");
	while(1)
	{
        if(bootloaderflag & OTA_UPDATE_FLAG)
        {
            printfu1("接受数据大小为%d \r\n", ota_instacne.Firm_num[i]);
            if(ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] % 4 == 0)
            {
                STM32_EraseFlash(STM32_A_START_PAGE_NUM, STM32_A_PAGE_NUM);
                for(i = 0; i < ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] / STM32_PAGE_SIZE; i++)
                {
                    W25Q64_ReadData(updata_instance.arry, STM32_PAGE_SIZE, i * 2048 + updata_instance.W25Q64_blockNB * 64 * 1024);
                    STM32_WriteFlash(STM32_A_PAGE_STARTADD + i * 2048, (uint32_t *)updata_instance.arry, STM32_PAGE_SIZE);
                }
                if(ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] % STM32_PAGE_SIZE != 0)
                {
                    W25Q64_ReadData(updata_instance.arry, ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] % STM32_PAGE_SIZE, i * 2048 + updata_instance.W25Q64_blockNB * 64 * 1024);
                    STM32_WriteFlash(STM32_A_PAGE_STARTADD + i * 2048, (uint32_t *)updata_instance.arry, ota_instacne.Firm_num[updata_instance.W25Q64_blockNB] % STM32_PAGE_SIZE);
                }
                if(updata_instance.W25Q64_blockNB == 0)
                {
                    ota_instacne.flag = 0;
                    AT24C02_WriteOTAInfo();
                }
                NVIC_SystemReset(); 
            }
            else
            {
                printfu1("接受数据错误\r\n");
                bootloaderflag &= ~OTA_UPDATE_FLAG;
            }
        }

	}
	
}
