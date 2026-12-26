#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

#define W25Q64_PAGESIZE 256
#define W25Q64_BLOCKSIZE (64UL * 1024UL)

static uint8_t external_flash[10 * W25Q64_BLOCKSIZE];
static uint8_t image[W25Q64_BLOCKSIZE + 128];
static uint8_t eeprom[256];
static unsigned resets, erases, eeprom_writes, programs;
static int fail_write;
static uint8_t reply;

int printfu1(char *format, ...);
void STM32_EraseFlash(uint16_t start, uint16_t count);
void STM32_WriteFlash(uint32_t addr, uint32_t *data, uint32_t count);
void W25Q64_Erase64KB(uint8_t block);
void W25Q64_BufferWrite(uint32_t addr, uint32_t count, uint8_t *data);
void W25Q64_PageProgram1(uint8_t *data, uint16_t count, uint32_t addr);
void W25Q64_ReadData(uint8_t *data, uint32_t count, uint32_t addr);
void AT24C02_ReadOTAInfo(void);
void AT24C02_WriteOTAInfo(void);
void NVIC_SystemReset(void);
uint16_t xmodeCRC(uint8_t *data, uint16_t count);

/* Generated from the current production files, without ARM handoff functions. */
#include "production.inc"

uint32_t bootloaderflag;
OTAInfo_TypeDef ota_instacne;
UpdateDat_Typedef updata_instance;

int printfu1(char *format, ...)
{
    if((uint8_t)format[0] < 0x20) reply = (uint8_t)format[0];
    return 0;
}

void NVIC_SystemReset(void) { resets++; }
void AT24C02_ReadOTAInfo(void) { memcpy(&ota_instacne, eeprom, SIZEOFOTAINFO); }
void AT24C02_WriteOTAInfo(void)
{
    memcpy(eeprom, &ota_instacne, SIZEOFOTAINFO);
    eeprom_writes++;
}

void STM32_EraseFlash(uint16_t start, uint16_t count)
{
    assert(start == STM32_A_START_PAGE_NUM && count == STM32_A_PAGE_NUM);
    memset((void *)(uintptr_t)(STM32_A_PAGE_STARTADD), 0xFF, count * STM32_PAGE_SIZE);
    erases++;
}

void STM32_WriteFlash(uint32_t addr, uint32_t *data, uint32_t count)
{
    uint8_t *dst = (uint8_t *)(uintptr_t)addr;
    uint8_t *src = (uint8_t *)data;
    uint32_t i;
    assert(addr >= STM32_A_PAGE_STARTADD && addr + count <= 0x08080000);
    assert((count % 4) == 0);
    for(i = 0; i < count; i++) dst[i] &= src[i];
    if(fail_write) dst[0] ^= 1;
}

void W25Q64_Erase64KB(uint8_t block)
{
    assert(block < 10);
    memset(external_flash + block * W25Q64_BLOCKSIZE, 0xFF, W25Q64_BLOCKSIZE);
}

void W25Q64_PageProgram1(uint8_t *data, uint16_t count, uint32_t addr)
{
    uint32_t i;
    assert(count > 0 && count <= 256);
    assert((addr % 256) + count <= 256);
    assert(addr + count <= sizeof(external_flash));
    for(i = 0; i < count; i++) external_flash[addr + i] &= data[i];
    programs++;
}

void W25Q64_ReadData(uint8_t *data, uint32_t count, uint32_t addr)
{
    assert(addr + count <= sizeof(external_flash));
    memcpy(data, external_flash + addr, count);
}

static void init_state(void)
{
    memset(external_flash, 0x55, sizeof(external_flash));
    memset(&ota_instacne, 0, sizeof(ota_instacne));
    memset(&updata_instance, 0, sizeof(updata_instance));
    memset(eeprom, 0, sizeof(eeprom));
    memset((void *)0x08000000, 0xA5, 512 * 1024);
    bootloaderflag = resets = erases = eeprom_writes = programs = reply = 0;
    fail_write = 0;
}

static void command(uint8_t value) { bootloader_switch(&value, 1); }

static void packet(uint32_t number, const uint8_t *data, int error)
{
    uint8_t frame[133];
    uint16_t crc;
    frame[0] = 1;
    frame[1] = (uint8_t)number;
    frame[2] = (uint8_t)~frame[1];
    memcpy(frame + 3, data, 128);
    crc = xmodeCRC(frame + 3, 128);
    frame[131] = (uint8_t)(crc >> 8);
    frame[132] = (uint8_t)crc;
    if(error == 1) frame[132] ^= 1;
    if(error == 2) frame[2] ^= 1;
    bootloader_switch(frame, sizeof(frame));
}

static void make_image(uint32_t length)
{
    uint32_t i, stack = 0x20010000, entry = STM32_A_PAGE_STARTADD + 65;
    for(i = 0; i < length; i++) image[i] = (uint8_t)(i * 71 + i / 128);
    memcpy(image, &stack, 4);
    memcpy(image + 4, &entry, 4);
}

static void start_download(uint8_t block)
{
    command('5');
    command('0' + block);
    assert(ota_instacne.Firm_num[block] == 0 && eeprom_writes == 1);
}

static void download(uint8_t block, uint32_t length)
{
    uint32_t i;
    start_download(block);
    for(i = 0; i < length / 128; i++)
    {
        packet(i + 1, image + i * 128, 0);
        assert(updata_instance.xmode_number == i + 1);
    }
    command(4);
    assert(bootloaderflag == 0 && resets == 0 && eeprom_writes == 2);
    assert(ota_instacne.Firm_num[block] == length);
    assert(memcmp(external_flash + block * W25Q64_BLOCKSIZE, image, length) == 0);
    /* Both adjacent blocks, including OTA block 0, must remain untouched. */
    assert(external_flash[block * W25Q64_BLOCKSIZE - 1] == 0x55);
    if(block < 9) assert(external_flash[(block + 1) * W25Q64_BLOCKSIZE] == 0x55);
    assert(external_flash[8192] == 0x55);
}

static void program_a(uint8_t block, uint32_t length)
{
    /* Emulate reboot so that only persisted metadata survives. */
    memset(&ota_instacne, 0, sizeof(ota_instacne));
    AT24C02_ReadOTAInfo();
    command('6');
    command('0' + block);
    assert(bootloaderflag & OTA_UPDATE_FLAG);
    bootloader_update();
    assert(resets == 1 && erases == 1 && bootloaderflag == 0);
    assert(memcmp((void *)(uintptr_t)(STM32_A_PAGE_STARTADD), image, length) == 0);
    assert(*(uint8_t *)(uintptr_t)(STM32_A_PAGE_STARTADD + length) == 0xFF);
    assert(*(uint8_t *)0x08000000 == 0xA5);
}

int main(int argc, char **argv)
{
    const uint32_t sizes[] = {128, 2048, 2176, 9472, 65536};
    unsigned b, n;
    uint32_t i, before, length;
    FILE *file;
    assert(VirtualAlloc((void *)0x08000000, 512 * 1024,
                        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) == (void *)0x08000000);

    for(b = 1; b <= 9; b += 8)
        for(n = 0; n < sizeof(sizes) / sizeof(sizes[0]); n++)
        {
            init_state(); make_image(sizes[n]);
            download((uint8_t)b, sizes[n]); program_a((uint8_t)b, sizes[n]);
        }
    puts("PASS: 10 download/copy cases, partial pages, exact pages, 64KB and sequence wrap");

    init_state(); make_image(2048); start_download(1);
    packet(1, image, 1); assert(updata_instance.xmode_number == 0);
    packet(1, image, 2); assert(updata_instance.xmode_number == 0);
    packet(2, image, 0); assert(updata_instance.xmode_number == 0);
    packet(1, image, 0); assert(updata_instance.xmode_number == 1);
    packet(1, image, 0); assert(updata_instance.xmode_number == 1);
    for(i = 1; i < 16; i++) packet(i + 1, image + i * 128, 0);
    before = programs;
    packet(16, image + 15 * 128, 0);
    assert(programs == before && updata_instance.xmode_number == 16);
    command(4);
    assert(memcmp(external_flash + W25Q64_BLOCKSIZE, image, 2048) == 0);
    puts("PASS: CRC, packet complement, out-of-order and duplicate packet handling");

    init_state(); make_image(sizeof(image)); start_download(1);
    for(i = 0; i < sizeof(image) / 128; i++) packet(i + 1, image + i * 128, 0);
    assert(bootloaderflag == 0 && ota_instacne.Firm_num[1] == 0);
    assert(external_flash[2 * W25Q64_BLOCKSIZE] == 0x55);
    puts("PASS: oversized download cannot overwrite adjacent block or commit length");

    init_state(); start_download(1); command(4);
    assert(bootloaderflag == 0 && eeprom_writes == 1 && resets == 0);
    for(n = 0; n < 3; n++)
    {
        ota_instacne.Firm_num[1] = n == 0 ? 0 : n == 1 ? 129 : 65540;
        updata_instance.W25Q64_blockNB = 1; bootloader_update();
        assert(erases == 0 && resets == 0);
    }
    ota_instacne.Firm_num[1] = 2048;
    bootloader_update(); assert(erases == 0 && resets == 0);
    puts("PASS: empty download, invalid metadata and invalid vector preserve A region");

    init_state(); make_image(2176); download(1, 2176);
    updata_instance.W25Q64_blockNB = 1; fail_write = 1; bootloader_update();
    assert(resets == 0 && erases == 1);
    puts("PASS: failed A-region write is detected before reboot");

    init_state(); make_image(1024);
    W25Q64_Erase64KB(1);
    W25Q64_BufferWrite(W25Q64_BLOCKSIZE + 17, 1024, image);
    assert(memcmp(external_flash + W25Q64_BLOCKSIZE + 17, image, 1024) == 0);
    puts("PASS: unaligned W25Q64 buffer write across multiple pages");

    if(argc > 1)
    {
        init_state(); memset(image, 0x1A, sizeof(image));
        file = fopen(argv[1], "rb"); assert(file != NULL);
        length = (uint32_t)fread(image, 1, sizeof(image), file); fclose(file);
        assert(length > 0 && length <= W25Q64_BLOCKSIZE);
        length = (length + 127) / 128 * 128;
        download(1, length); program_a(1, length);
        puts("PASS: supplied application BIN survives download, metadata reload and A copy byte for byte");
    }
    return 0;
}
