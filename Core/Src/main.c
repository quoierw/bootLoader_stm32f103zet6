#include "main.h"
uint8_t recArry[256];
uint32_t sendArry[2048];
OTAInfo_TypeDef ota_instacne;


int main(void)
{
	usart_init(921600);
    AT24C02_Init();
	uint32_t i = 0;

    printfu1("start\r\n");

    branch_info();
    
	printfu1("\r\n");
	while(1)
	{


	}
	
}
