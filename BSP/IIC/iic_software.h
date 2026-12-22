#ifndef __IIC_SOFTWARE_H
#define __IIC_SOFTWARE_H

#include "stm32f10x.h"
#include "delay.h"
#define IIC_SCL_PIN GPIO_Pin_6
#define IIC_SDA_PIN GPIO_Pin_7
void IIC_Init(void);

void IIC_Start(void);

void IIC_Stop(void);

void IIC_WriteByte(uint8_t data);

uint8_t IIC_ReadByte(void);

uint8_t IIC_recAck(void);

void IIC_sendAck(uint8_t BitVal);

#endif 
