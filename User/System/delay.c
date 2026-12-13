#include "delay.h"

void delay_us(uint32_t xus)
{
    uint32_t xticks = xus * 72 - 1;
    SysTick->LOAD = xticks;
    SysTick->CTRL = ~SysTick_CTRL_COUNTFLAG_Msk | SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;
    while((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);
    SysTick->CTRL = ~SysTick_CTRL_COUNTFLAG_Msk | ~SysTick_CTRL_ENABLE_Msk;
}

void delay_ms(uint32_t xms)
{
    uint32_t i = 0;
    for(i = 0; i < xms; i++)
    {
        delay_us(1000);
    }
}