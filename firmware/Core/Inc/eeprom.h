/**
 ******************************************************************************
 * @file    eeprom.h
 * @brief   EEPROM emulation in STM32F103 internal flash interface
 ******************************************************************************
 */

#ifndef EEPROM_H
#define EEPROM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "charger.h"

/* ============================================================================
 * STORED PROFILE STRUCTURE
 * ========================================================================== */
typedef struct {
    uint32_t        magic;              /* Magic word for validation */
    uint16_t        version;            /* Data structure version */
    ChargerParams_t params;             /* Charger parameters */
    float           voltCalFactor;      /* Voltage calibration factor */
    float           currCalFactor;      /* Current calibration factor */
    float           currZeroOffset;     /* Current zero offset (V) */
    uint8_t         activeProfile;      /* Last active profile index */
    uint8_t         reserved[11];       /* Reserved for future use */
    uint32_t        crc;                /* CRC32 checksum */
} StoredConfig_t;

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize EEPROM emulation (check flash pages, restore if needed)
 * @retval true if valid data was found and loaded
 */
bool EEPROM_Init(void);

/**
 * @brief  Load configuration from flash
 * @param  config  Pointer to configuration structure to fill
 * @retval true if valid data loaded, false if using defaults
 */
bool EEPROM_LoadConfig(StoredConfig_t *config);

/**
 * @brief  Save configuration to flash
 * @param  config  Pointer to configuration to save
 * @retval true if save was successful
 */
bool EEPROM_SaveConfig(const StoredConfig_t *config);

/**
 * @brief  Save a named profile
 * @param  index   Profile index (0 to EEPROM_MAX_PROFILES-1)
 * @param  params  Parameters to save in profile
 * @retval true if save was successful
 */
bool EEPROM_SaveProfile(uint8_t index, const ChargerParams_t *params);

/**
 * @brief  Load a profile
 * @param  index   Profile index (0 to EEPROM_MAX_PROFILES-1)
 * @param  params  Buffer to fill with profile parameters
 * @retval true if valid profile loaded
 */
bool EEPROM_LoadProfile(uint8_t index, ChargerParams_t *params);

/**
 * @brief  Erase all stored data and reset to factory defaults
 * @retval true if erase was successful
 */
bool EEPROM_FactoryReset(void);

/**
 * @brief  Calculate CRC32 of data block
 * @param  data    Pointer to data
 * @param  len     Data length in bytes
 * @retval CRC32 value
 */
uint32_t EEPROM_CalculateCRC(const uint8_t *data, uint32_t len);

/**
 * @brief  Check if stored data CRC is valid
 * @param  config  Pointer to configuration to check
 * @retval true if CRC is valid
 */
bool EEPROM_ValidateCRC(const StoredConfig_t *config);

#ifdef __cplusplus
}
#endif

#endif /* EEPROM_H */
