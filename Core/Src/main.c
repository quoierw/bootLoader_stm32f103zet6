#include "stm32f10x.h"
#include "usart.h"
#include "../../BSP/W25Q64/W25Q64.h"
#include "delay.h"
#include "flash.h"

uint32_t recArry[256];
uint32_t sendArry[2048];

int main(void)
{
	usart_init(921600);
	uint32_t i = 0;
    uint32_t j = 0;
    uint8_t mf = 0;
    uint16_t ID = 0;

    printfu1("start\r\n");

    for(i = 0; i < 2048; i++)
    {
        sendArry[i] = i;
    }
    STM32_EraseFlash(252, 4);
    STM32_WriteFlash(0x08000000 + 252 * 2048, sendArry, 2048 * 4);
    for (i = 0; i < 2048; i++)
    {
        printfu1("%04d = 0X%.8X \r\n", i, *((uint32_t *)(0x08000000 + 252 * 2048 + i * 4)));
    }

//     for(i = 0; i < 256; i++)
//     {
//         for(j = 0; j < 256; j++)
//         { 
//             sendArry[j] = i;
//         }        
//         W25Q64_PageProgram(sendArry,256,i);
//     }
// //    delay_ms(10);
//     for(i = 0; i < 256; i++)
//     {
//         W25Q64_ReadData(recArry, 256, i*256);
//         for(j = 0; j < 256; j++)
//         {
//             if(j % 16 == 0)
//             {
// 			    printfu1("\r\n");
//             }
//             printfu1("[%05d][0X%.2X]= 0X%.2X", 256 * i + j, j, recArry[j]);
//         }
//        printfu1("[%05d][0X%.2X]= 0X%.2X", 256 * i + j, j, recArry[j]);
//         printfu1("\r\n");

//     }

	printfu1("\r\n");
	while(1)
	{


	}
	
}
