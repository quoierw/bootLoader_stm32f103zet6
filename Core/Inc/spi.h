#ifndef __SPI_H
#define __SPI_H

#include "stm32f10x.h"

#define SPI_ENABLE 0
#define SPI_DISABLE 1
#define SPI_CS(x) GPIO_WriteBit(GPIOA, GPIO_Pin_4, x)

#define SPI_DUMMPYBYTE      0xFF
void spi_init(void);

uint8_t spi_swapbyte(uint8_t data);

void spi_write(uint8_t *data, uint32_t datalen);

void spi_read(uint8_t *rdata, uint32_t datalen);

#endif
