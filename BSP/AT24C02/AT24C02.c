#include "AT24C02.h"

void AT24C02_Init(void)
{
    IIC_Init();
}

void AT24C02_WriteByte(uint8_t reg, uint8_t data)
{
    IIC_Start();

    IIC_WriteByte(AT24C02_IIC_ADDRESS);
    IIC_recAck();
    IIC_WriteByte(reg);
    IIC_recAck();
    IIC_WriteByte(data);
    IIC_recAck();
    IIC_Stop();

}

void AT24C02_PageWrite(uint8_t reg, uint16_t datalen, uint8_t* data)
{
    uint16_t i = 0;
    IIC_Start();

    IIC_WriteByte(AT24C02_IIC_ADDRESS);
    IIC_recAck();
    IIC_WriteByte(reg);
    IIC_recAck();

    for(i = 0; i < datalen; i++)
    {
        IIC_WriteByte(data[i]);
        IIC_recAck();
    }

    IIC_Stop();
}


void AT24C02_Polling(void)
{
    uint8_t recVal = 0;
    do{
        IIC_Start();
        IIC_WriteByte(AT24C02_IIC_ADDRESS);
        recVal = IIC_recAck();
        IIC_Stop();
    }while(recVal != 0);
}

void AT24C02_BufferWrite(uint8_t reg, uint16_t numToWrite, uint8_t* data)
{
    uint8_t numOfPage = numToWrite / AT24C02_PAGESIZE;
    uint8_t numOfSingle = numToWrite % AT24C02_PAGESIZE;
    uint16_t addr = reg % AT24C02_PAGESIZE;
    uint16_t count = AT24C02_PAGESIZE - addr;
    uint16_t temp = 0;
    if(0 == addr)
    {
        if(numOfPage > 0)
        {
            while(numOfPage--)
            {
                AT24C02_PageWrite(reg, AT24C02_PAGESIZE, data);
                AT24C02_Polling();
                data += AT24C02_PAGESIZE;
                reg += AT24C02_PAGESIZE;
            }
            if(0 != numOfSingle)
            {
                AT24C02_PageWrite(reg, numOfSingle, data);
                AT24C02_Polling();
            }
        }
        else
        {
                AT24C02_PageWrite(reg, numOfSingle, data);
                AT24C02_Polling();
        }
    }
    else
    {   
        if(numOfPage > 0)
        {
            numToWrite -= count;
            numOfPage = numToWrite / AT24C02_PAGESIZE;  
            numOfSingle = numToWrite % AT24C02_PAGESIZE;
            AT24C02_PageWrite(reg, count, data);
            AT24C02_Polling();
            data += count;
            reg += count;

            while(numOfPage--)
            {
                AT24C02_PageWrite(reg, AT24C02_PAGESIZE, data);
                AT24C02_Polling();
                data += AT24C02_PAGESIZE;
                reg += AT24C02_PAGESIZE;
            }
            if(0 != numOfSingle)
            {
                AT24C02_PageWrite(reg, numOfSingle, data);
                AT24C02_Polling();
            }            
        }
        else
        {
            if(count > numOfSingle)
            {
                AT24C02_PageWrite(reg, numOfSingle, data);
                AT24C02_Polling();
            }
            else
            {
                temp = numOfSingle - count;
                AT24C02_PageWrite(reg, count, data);
                AT24C02_Polling();
                data += count;
                reg += count;

                AT24C02_PageWrite(reg, temp, data);
                AT24C02_Polling();
            }
        }
    }
}

void AT24C02_ReadByte(uint8_t reg, uint16_t datalen, uint8_t* data)
{
    int i = 0;
    IIC_Start();

    IIC_WriteByte(AT24C02_IIC_ADDRESS);
    IIC_recAck();
    IIC_WriteByte(reg);
    IIC_recAck();

    IIC_Start();

    IIC_WriteByte(AT24C02_IIC_ADDRESS | 0x01);
    IIC_recAck();
    for(i = 0; i < datalen; i++)
    {
        data[i] = IIC_ReadByte();
        if(i < datalen - 1)
            IIC_sendAck(0);
        else
            IIC_sendAck(1);
    }
    IIC_Stop();
}

void AT24C02_ReadOTAInfo(void)
{
    memset(&ota_instacne, 0, SIZEOFOTAINFO);
    AT24C02_ReadByte(0, SIZEOFOTAINFO, (uint8_t *)&ota_instacne);
}

void AT24C02_WriteOTAInfo(void)
{
    AT24C02_BufferWrite(0, SIZEOFOTAINFO, (uint8_t *)(&ota_instacne));
}
