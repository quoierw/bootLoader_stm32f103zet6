#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"
#include "stdio.h"
#include "string.h"
#include "stdarg.h"

#define RX_BUFFER_NUMBER    2048
#define RX_MAX_SIZE         256
#define START_END_ARRY_SIZE  10

typedef struct 
{
    uint8_t* start;
    uint8_t* end;
}startEnd_TypeDef;

typedef struct 
{
    uint16_t counter;
    startEnd_TypeDef buffer[START_END_ARRY_SIZE];
    startEnd_TypeDef* in;
    startEnd_TypeDef* out;
    startEnd_TypeDef* end;
}ring_TypDef;

extern ring_TypDef ring;
extern uint8_t rx_buffer[RX_BUFFER_NUMBER];

void ring_init(void);
void dma_init(void);
void usart_init(uint32_t baudRate);
int printfu1(char *format, ...);



#endif
