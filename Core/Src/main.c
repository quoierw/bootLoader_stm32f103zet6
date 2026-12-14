#include "stm32f10x.h"
#include "usart.h"
#include "../../BSP/W25Q64/W25Q64.h"
#include "delay.h"
uint8_t recArry[256];
uint8_t sendArry[256];

int main(void)
{
	usart_init(921600);
	int i = 0;
    int j = 0;
    uint8_t mf = 0;
    uint16_t ID = 0;
    W25Q64_Init();
    printfu1("start\r\n");

    W25Q64_Erase64KB(0);

    for(i = 0; i < 256; i++)
    {
        for(j = 0; j < 256; j++)
        {
            sendArry[j] = i;
        }        
        W25Q64_PageProgram(sendArry,256,i);
    }
//    delay_ms(10);
    for(i = 0; i < 256; i++)
    {
        W25Q64_ReadData(recArry, 256, i*256);
        for(j = 0; j < 256; j++)
        {
            if(j % 16 == 0)
            {
			    printfu1("\r\n");
            }
            printfu1("[%05d][0X%.2X]= 0X%.2X", 256 * i + j, j, recArry[j]);
        }
        printfu1("\r\n");

    }

	printfu1("\r\n");
	while(1)
	{


	}
	
}
