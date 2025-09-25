/* flash_eeprom.c */
#include "flash_eeprom.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_flash.h"  // 必须包含

// -------- 配置区 --------
#define EEPROM_PAGE         384                 // 对应地址 0x08030000
#define EEPROM_ADDR         0x08030000          // 存储起始地址
#define EEPROM_SIZE         sizeof(WifiConfig_t) // 实际使用大小

void readWifiConfig(WifiConfig_t* cfg)
{
    // 直接从 Flash 地址拷贝数据
    memcpy(cfg, (void*)EEPROM_ADDR, sizeof(WifiConfig_t));
}

HAL_StatusTypeDef saveWifiConfig(WifiConfig_t* cfg)
{
    // 1. 解锁 Flash
    if (HAL_FLASH_Unlock() != HAL_OK) {
        return HAL_ERROR;
    }

    // 2. 擦除页面（必须先擦再写）
    FLASH_EraseInitTypeDef erase;
    uint32_t page_error = 0;

    erase.TypeErase   = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = EEPROM_ADDR;     // 起始地址
    erase.NbPages     = 1;               // 只擦一页（1KB）

    if (HAL_FLASHEx_Erase(&erase, &page_error) != HAL_OK) {
        HAL_FLASH_Lock();  // 擦除失败也要上锁
        return HAL_ERROR;
    }

    // 3. 写入数据（按 word 写入，每次 4 字节）
    uint8_t* p = (uint8_t*)cfg;
    for (int i = 0; i < sizeof(WifiConfig_t); i += 4) {
        uint32_t data = *(uint32_t*)&p[i];
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, EEPROM_ADDR + i, data) != HAL_OK) {
            HAL_FLASH_Lock();
            return HAL_ERROR;
        }
    }

    // 4. 锁定 Flash，防止误操作
    HAL_FLASH_Lock();

    return HAL_OK;
}
