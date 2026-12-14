#include "iic_software.h"

void IIC_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStruct.GPIO_Pin = IIC_SCL_PIN | IIC_SDA_PIN;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);
    GPIO_WriteBit(GPIOB, IIC_SCL_PIN | IIC_SDA_PIN, Bit_SET);
}

void IIC_SCL_W(uint8_t BitVal)
{
    GPIO_WriteBit(GPIOB, IIC_SCL_PIN, (BitAction)BitVal);
    delay_us(2);
}

void IIC_SDA_W(uint8_t BitVal)
{
    GPIO_WriteBit(GPIOB, IIC_SDA_PIN, (BitAction)BitVal);
    delay_us(2);
}

uint8_t IIC_SDA_R(void)
{
    uint8_t recVal = 0;
    recVal = GPIO_ReadInputDataBit(GPIOB, IIC_SDA_PIN);
    delay_us(2);
    return recVal;
}

void IIC_Start(void)
{
    IIC_SDA_W(1);
    IIC_SCL_W(1);
    IIC_SDA_W(0);
    IIC_SCL_W(0);
}

void IIC_Stop(void)
{
    IIC_SDA_W(0);
    IIC_SCL_W(1);
    IIC_SDA_W(1);
}

void IIC_WriteByte(uint8_t data)
{
    uint8_t i = 0;
    for(i = 0; i < 8; i++)
    {
        if(data & (0x80 >> i))
        {
            IIC_SDA_W(1);
        }
        else
        {
            IIC_SDA_W(0);
        }
        IIC_SCL_W(1);
        IIC_SCL_W(0);
    }
    IIC_SDA_W(1);
}

uint8_t IIC_ReadByte(void)
{
    uint8_t recVal = 0;
    uint8_t i = 0;
    IIC_SDA_W(1);
    for(i = 0; i < 8; i++)
    {
        IIC_SCL_W(1);
        if(IIC_SDA_R())
        {
            recVal |= (0x80 >> i);
        }
        IIC_SCL_W(0);
    }
    return recVal;
}

uint8_t IIC_recAck(void)
{
    uint8_t recVal;
    IIC_SCL_W(1);
    recVal = IIC_SDA_R();
    IIC_SCL_W(0);
    return recVal;
}

void IIC_sendAck(uint8_t BitVal)
{
    IIC_SDA_W(BitVal);
    IIC_SCL_W(1);
    IIC_SCL_W(0);
}