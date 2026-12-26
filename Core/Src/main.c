#include "main.h"
uint32_t bootloaderflag;
OTAInfo_TypeDef ota_instacne;
UpdateDat_Typedef updata_instance;
uint8_t recArray[256];

uint8_t arry[5] = {0x02, 0x02, 0x03, 0x04, 0x05};

int main(void)
{
	usart_init(921600);
    AT24C02_Init();
    W25Q64_Init();

    branch_info();
    
	while(1)
	{
        if(ring.in != ring.out)
        {
            bootloader_switch(ring.out->start, ring.out->end - ring.out->start + 1);
			ring.out++;
			if(ring.out == ring.end)
			{
				ring.out = &ring.buffer[0];
			}
        }
        if(bootloaderflag & OTA_XMODEC_FLAG)
        {
            updata_instance.xmode_timeout++;
            if(updata_instance.xmode_timeout >= 10)
            {
                printfu1("C");
                updata_instance.xmode_timeout = 0;
            }
            else
            {
                delay_ms(100);
            }
        }


        if(bootloaderflag & OTA_UPDATE_FLAG)
        {
            bootloader_update();
        }

	}
}
