#ifndef __MAIN_H
#define __MAIN_H

#include "stm32f10x.h"
#include "usart.h"
#include "string.h"
#include "../../BSP/W25Q64/W25Q64.h"
#include "../../BSP/BootLoader/bootloader.h"
#include "../../BSP/AT24C02/AT24C02.h"
#include "delay.h"
#include "flash.h"

#define STM32_PAGE_NUM 256
#define STM32_PAGE_SIZE 2048

#define STM32_B_PAGE_STARTADD   0X08000000
#define STM32_B_PAGE_NUM        20

#define STM32_A_START_PAGE_NUM        20
#define STM32_A_PAGE_NUM        STM32_PAGE_NUM - STM32_B_PAGE_NUM
#define STM32_A_PAGE_STARTADD   STM32_B_PAGE_STARTADD + STM32_B_PAGE_NUM * STM32_PAGE_SIZE
#define OTA_FLAG 0x12345678

#define OTA_UPDATE_FLAG 0x00000001
#define OTA_XMODEC_FLAG 0x00000002
#define OTA_XMODED_FLAG 0x00000004
#define OTA_VERSION_SET_FLAG 0x00000008
#define OTA_FLASH_FLAG 0x00000010
#define OTA_FLASH_XMODEC_FLAG 0x00000020
#define OTA_FLASH_PROGRAMMING_FLAG 0x00000040


typedef struct 
{
    uint32_t flag;
    uint32_t Firm_num[11];
    uint8_t OTA_Version[32];
}OTAInfo_TypeDef;

typedef struct 
{
    uint8_t arry[2048];
    uint32_t W25Q64_blockNB;
    uint32_t xmode_timeout;
    uint32_t xmode_number;
}UpdateDat_Typedef;

extern OTAInfo_TypeDef ota_instacne;
extern UpdateDat_Typedef updata_instance;
extern uint32_t bootloaderflag;

#define SIZEOFOTAINFO   sizeof(OTAInfo_TypeDef)

#endif