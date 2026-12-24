#include "usart.h"

uint8_t rx_buffer[RX_BUFFER_NUMBER];
ring_TypDef ring;
char stringbuff[RX_BUFFER_NUMBER];


void usart_init(uint32_t baudRate)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    USART_InitTypeDef USART_InitStruct;
    USART_InitStruct.USART_BaudRate = baudRate;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART1, &USART_InitStruct);
    USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);
    USART_DMACmd(USART1, USART_DMAReq_Rx, ENABLE);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_Init(&NVIC_InitStruct);
    
    ring_init();
    dma_init();

    USART_Cmd(USART1, ENABLE);
}

void ring_init(void)
{
    ring.counter = 0;
    ring.in = &ring.buffer[0];
    ring.in->start = rx_buffer;
    ring.out = &ring.buffer[0];
    ring.end = &ring.buffer[START_END_ARRY_SIZE - 1];
}


void dma_init(void)
{
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
    DMA_InitTypeDef DMA_InitStruct;
    DMA_InitStruct.DMA_BufferSize = RX_MAX_SIZE + 1;
    DMA_InitStruct.DMA_DIR = DMA_DIR_PeripheralSRC;
    DMA_InitStruct.DMA_M2M = DMA_M2M_Disable;
    DMA_InitStruct.DMA_MemoryBaseAddr = (uint32_t)rx_buffer;
    DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStruct.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&(USART1->DR);
    DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStruct.DMA_Priority = DMA_Priority_VeryHigh;

    DMA_Init(DMA1_Channel5, &DMA_InitStruct);
    DMA_Cmd(DMA1_Channel5, ENABLE);
}


int printfu1(char *format, ...)
{
    va_list vap;
    int ret = 0;
    int i = 0;
    va_start(vap, format);
    ret = vsprintf(stringbuff, format, vap);
    va_end(vap);
    for(i = 0; i < strlen(stringbuff); i++)
    {
        while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == 0);
        USART_SendData(USART1, stringbuff[i]);
    }
    while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == 0);
    return ret;
}



void USART1_IRQHandler(void)
{
    if(USART_GetITStatus(USART1, USART_IT_IDLE) != RESET)
    {
        USART_ClearITPendingBit(USART1, USART_IT_IDLE);
        USART_ReceiveData(USART1);
        ring.counter += RX_MAX_SIZE + 1 - DMA_GetCurrDataCounter(DMA1_Channel5);
        ring.in->end = &rx_buffer[ring.counter - 1];
        ring.in++;
        if(ring.in == ring.end)
        {
            ring.in = &ring.buffer[0];
        }
        if(RX_BUFFER_NUMBER - ring.counter >= RX_MAX_SIZE)
        {
            ring.in->start = &rx_buffer[ring.counter];
        }
        else
        {
            ring.in->start = rx_buffer;
            ring.counter = 0;
        }
        DMA_Cmd(DMA1_Channel5, DISABLE);
        DMA1_Channel5->CMAR = (uint32_t)ring.in->start;
        DMA_SetCurrDataCounter(DMA1_Channel5, RX_MAX_SIZE + 1);
        DMA_Cmd(DMA1_Channel5, ENABLE);

    }
}