#include "stm32f10x.h"
#include "usart.h"
#include "../../BSP/AT24C02/AT24C02.h"
uint8_t recArry[256];
uint8_t sendArry[256];
int main(void)
{
	usart_init(921600);
	int i = 0;
    uint8_t recVal = 0;
    printfu1("start");
    AT24C02_Init();
    // AT24C02_WriteByte(0x00, 0x66);
    for(i = 0; i < 256; i++)
    {
        sendArry[i] = 0xAA;
    }
    AT24C02_BufferWrite(0xF3, 13, sendArry);
    AT24C02_ReadByte(0x00, 256, &recArry[0]);
	
	for(i = 0; i < 256; i++)
	{
		if(i % 8 == 0)
		{
			printfu1("\r\n");
		}
		printfu1("r[0X%.2X]=0X%.2X ", i, recArry[i]);
	}
	printfu1("\r\n");
	while(1)
	{
		// delay_ms(1000);
        // rintfu1("%d %c %x \r\n", 0x30, 0x30, 0x30);
        // if(ring.in != ring.out)
        // {
		// 	printfu1("本次接收了%d字节数据\r\n", ring.out->end - ring.out->start + 1);
        //     for(i = 0; i < ring.out->end - ring.out->start + 1; i++)
        //     {
        //         printfu1("%c", ring.out->start[i]);
        //     }
		// 	printfu1("\r\n");
		// 	ring.out++;
		// 	if(ring.out == ring.end)
		// 	{
		// 		ring.out = &ring.buffer[0];
		// 	}
        // }

	}
	
}
