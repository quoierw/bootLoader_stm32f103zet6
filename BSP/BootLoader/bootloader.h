#ifndef __BOOTLOADER_H
#define __BOOTLOADER_H

typedef void (*load_typedef)(void);

void branch_info(void);

void bootloader_switch(uint8_t *data, uint16_t len);

void bootloader_update(void);

uint16_t xmodeCRC(uint8_t *data, uint16_t datalen);

#endif
