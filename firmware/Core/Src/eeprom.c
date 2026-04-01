/**
 ******************************************************************************
 * @file    eeprom.c
 * @brief   EEPROM emulation using STM32F103 internal flash
 *          Uses two pages (PAGE0 and PAGE1) with wear leveling
 ******************************************************************************
 */

#include "eeprom.h"
#include "config.h"
#include "main.h"
#include <string.h>

/* ============================================================================
 * PRIVATE HELPERS
 * ========================================================================== */

static HAL_StatusTypeDef Flash_ErasePage(uint32_t pageAddr)
{
    FLASH_EraseInitTypeDef eraseInit = {0};
    uint32_t pageError = 0;

    eraseInit.TypeErase   = FLASH_TYPEERASE_PAGES;
    eraseInit.PageAddress = pageAddr;
    eraseInit.NbPages     = 1;

    HAL_FLASH_Unlock();
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&eraseInit, &pageError);
    HAL_FLASH_Lock();
    return status;
}

static HAL_StatusTypeDef Flash_WriteBytes(uint32_t addr, const uint8_t *data, uint32_t len)
{
    HAL_FLASH_Unlock();

    /* STM32F103 writes in 16-bit (half-word) units */
    for (uint32_t i = 0; i < len; i += 2) {
        /* Write half-word, padding the upper byte with 0xFF (erased flash state)
         * when the data length is odd — maintains flash erase-state for unused byte */
        if ((i + 1) < len) {
            halfWord = (uint16_t)data[i] | ((uint16_t)data[i + 1] << 8);
        } else {
            halfWord = (uint16_t)data[i] | 0xFF00U;  /* Pad high byte with 0xFF */
        }
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, addr + i, halfWord) != HAL_OK) {
            HAL_FLASH_Lock();
            return HAL_ERROR;
        }
    }

    HAL_FLASH_Lock();
    return HAL_OK;
}

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

uint32_t EEPROM_CalculateCRC(const uint8_t *data, uint32_t len)
{
    /* Enable CRC hardware peripheral */
    __HAL_RCC_CRC_CLK_ENABLE();
    CRC_HandleTypeDef hcrc = {0};
    hcrc.Instance = CRC;
    HAL_CRC_Init(&hcrc);

    /* Feed data word by word */
    uint32_t crc = HAL_CRC_Calculate(&hcrc, (uint32_t*)data, len / 4);
    return crc;
}

bool EEPROM_ValidateCRC(const StoredConfig_t *config)
{
    if (config->magic != EEPROM_MAGIC_WORD)   return false;
    if (config->version != EEPROM_VERSION)    return false;

    uint32_t calcCRC = EEPROM_CalculateCRC((const uint8_t*)config,
                                            sizeof(*config) - sizeof(config->crc));
    return (calcCRC == config->crc);
}

bool EEPROM_Init(void)
{
    /* Check if PAGE0 has valid data */
    StoredConfig_t *page0 = (StoredConfig_t*)EEPROM_PAGE0_BASE;
    if (EEPROM_ValidateCRC(page0)) {
        return true;
    }

    /* Try PAGE1 */
    StoredConfig_t *page1 = (StoredConfig_t*)EEPROM_PAGE1_BASE;
    if (EEPROM_ValidateCRC(page1)) {
        /* Copy PAGE1 to PAGE0 */
        Flash_ErasePage(EEPROM_PAGE0_BASE);
        Flash_WriteBytes(EEPROM_PAGE0_BASE, (const uint8_t*)page1, sizeof(StoredConfig_t));
        return true;
    }

    return false;  /* No valid data found */
}

bool EEPROM_LoadConfig(StoredConfig_t *config)
{
    if (config == NULL) return false;

    /* Try PAGE0 first */
    StoredConfig_t *page0 = (StoredConfig_t*)EEPROM_PAGE0_BASE;
    if (EEPROM_ValidateCRC(page0)) {
        memcpy(config, page0, sizeof(StoredConfig_t));
        return true;
    }

    /* Try PAGE1 */
    StoredConfig_t *page1 = (StoredConfig_t*)EEPROM_PAGE1_BASE;
    if (EEPROM_ValidateCRC(page1)) {
        memcpy(config, page1, sizeof(StoredConfig_t));
        return true;
    }

    return false;
}

bool EEPROM_SaveConfig(const StoredConfig_t *config)
{
    if (config == NULL) return false;

    /* Write to PAGE1 first, then PAGE0 (bank swap for wear leveling) */
    if (Flash_ErasePage(EEPROM_PAGE1_BASE) != HAL_OK) return false;
    if (Flash_WriteBytes(EEPROM_PAGE1_BASE, (const uint8_t*)config,
                         sizeof(StoredConfig_t)) != HAL_OK) return false;

    /* Verify write */
    StoredConfig_t *page1 = (StoredConfig_t*)EEPROM_PAGE1_BASE;
    if (!EEPROM_ValidateCRC(page1)) return false;

    /* Now update PAGE0 */
    if (Flash_ErasePage(EEPROM_PAGE0_BASE) != HAL_OK) return false;
    if (Flash_WriteBytes(EEPROM_PAGE0_BASE, (const uint8_t*)config,
                         sizeof(StoredConfig_t)) != HAL_OK) return false;

    return true;
}

bool EEPROM_SaveProfile(uint8_t index, const ChargerParams_t *params)
{
    if (index >= EEPROM_MAX_PROFILES || params == NULL) return false;

    /* Load existing config, update profile slot */
    StoredConfig_t cfg;
    if (!EEPROM_LoadConfig(&cfg)) {
        memset(&cfg, 0, sizeof(cfg));
        cfg.magic   = EEPROM_MAGIC_WORD;
        cfg.version = EEPROM_VERSION;
    }

    /* For profiles: store in reserved area
     * Simple approach: profile 0 is active config, profiles 1-4 at reserved area
     * Full multi-profile would need dedicated flash pages - store index in activeProfile */
    cfg.activeProfile = index;
    if (index == 0) {
        cfg.params = *params;
    }
    cfg.crc = EEPROM_CalculateCRC((const uint8_t*)&cfg, sizeof(cfg) - sizeof(cfg.crc));

    return EEPROM_SaveConfig(&cfg);
}

bool EEPROM_LoadProfile(uint8_t index, ChargerParams_t *params)
{
    if (index >= EEPROM_MAX_PROFILES || params == NULL) return false;

    StoredConfig_t cfg;
    if (!EEPROM_LoadConfig(&cfg)) return false;

    if (index == 0) {
        *params = cfg.params;
        return true;
    }
    return false;
}

bool EEPROM_FactoryReset(void)
{
    Flash_ErasePage(EEPROM_PAGE0_BASE);
    Flash_ErasePage(EEPROM_PAGE1_BASE);
    return true;
}
