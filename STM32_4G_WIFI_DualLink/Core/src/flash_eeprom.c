#include "flash_eeprom.h"
#include "stm32f1xx_ll_flash.h"

void readWifiConfig(WifiConfig_t* cfg)
{
    memcpy(cfg, (void*)EEPROM_ADDR, sizeof(WifiConfig_t));
}

HAL_StatusTypeDef saveWifiConfig(WifiConfig_t* cfg)
{
    LL_FLASH_Unlock();
    FLASH_Erase_Sector(FLASH_SECTOR, VOLTAGE_RANGE_3);

    uint8_t* p = (uint8_t*)cfg;
    for (int i = 0; i < sizeof(WifiConfig_t); i += 4) {
        uint32_t data = *(uint32_t*)&p[i];
        if (LL_FLASH_ProgramWord(EEPROM_ADDR + i, data) != SUCCESS) {
            LL_FLASH_Lock();
            return HAL_ERROR;
        }
    }
    LL_FLASH_Lock();
    return HAL_OK;
}
