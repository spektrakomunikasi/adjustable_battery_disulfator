/**
 ******************************************************************************
 * @file    charger.h
 * @brief   Battery charger state machine interface
 ******************************************************************************
 */

#ifndef CHARGER_H
#define CHARGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

/* ============================================================================
 * CHARGING MODES
 * ========================================================================== */
typedef enum {
    CHARGE_MODE_CC           = 0,   /* Constant Current - Normal Charging */
    CHARGE_MODE_DISULFATION  = 1,   /* CC + High-frequency pulse injection */
    CHARGE_MODE_FLOAT        = 2,   /* Float Equalization */
    CHARGE_MODE_COUNT        = 3
} ChargeMode_t;

/* ============================================================================
 * CHARGER STATES
 * ========================================================================== */
typedef enum {
    CHARGER_STATE_IDLE          = 0,   /* Idle, waiting for start */
    CHARGER_STATE_BATT_CHECK    = 1,   /* Battery detection & validation */
    CHARGER_STATE_SOFTSTART     = 2,   /* Soft-start ramp */
    CHARGER_STATE_CHARGING      = 3,   /* Active charging */
    CHARGER_STATE_PULSING       = 4,   /* Disulfation pulse active */
    CHARGER_STATE_FLOAT         = 5,   /* Float equalization */
    CHARGER_STATE_COMPLETE      = 6,   /* Charging complete */
    CHARGER_STATE_FAULT         = 7,   /* Fault condition */
    CHARGER_STATE_PAUSED        = 8    /* Paused by user */
} ChargerState_t;

/* ============================================================================
 * FAULT CODES
 * ========================================================================== */
typedef enum {
    FAULT_NONE              = 0x0000,
    FAULT_OVERCURRENT       = 0x0001,
    FAULT_OVERVOLTAGE       = 0x0002,
    FAULT_OVERTEMPERATURE   = 0x0004,
    FAULT_REVERSE_POLARITY  = 0x0008,
    FAULT_LOW_VOLTAGE       = 0x0010,
    FAULT_TIMEOUT           = 0x0020,
    FAULT_PSU_UNDERVOLTAGE  = 0x0040,
    FAULT_PSU_OVERVOLTAGE   = 0x0080,
    FAULT_WATCHDOG          = 0x0100,
    FAULT_HARDWARE          = 0x0200
} FaultCode_t;

/* ============================================================================
 * CHARGER PARAMETERS (user-adjustable)
 * ========================================================================== */
typedef struct {
    uint16_t    battCapacity_Ah;        /* Battery capacity in Ah */
    uint8_t     chargeCurrent_A;        /* Target charging current (5-30A) */
    float       targetVoltage_V;        /* CC mode target voltage (14.0-14.8V) */
    float       floatVoltage_V;         /* Float mode voltage (13.6-13.8V) */
    uint8_t     pulseFreq_kHz;          /* Disulfation pulse frequency (3-10kHz) */
    uint8_t     pulseInterval_s;        /* Pulse injection interval (2-10s) */
    uint8_t     pulseWidth_pct;         /* Pulse duty cycle (20-80%) */
    uint8_t     tempThreshold_C;        /* Over-temp shutdown threshold (40-65°C) */
    uint8_t     timeout_hr;             /* Charging timeout (1-72h) */
    uint8_t     softStartTime_s;        /* Soft-start duration (2-10s) */
    ChargeMode_t mode;                  /* Active charging mode */
} ChargerParams_t;

/* ============================================================================
 * CHARGER STATUS (real-time data)
 * ========================================================================== */
typedef struct {
    ChargerState_t  state;              /* Current state */
    ChargeMode_t    mode;               /* Active mode */
    FaultCode_t     faultCode;          /* Active faults (bitmask) */
    float           battVoltage_V;      /* Measured battery voltage */
    float           battCurrent_A;      /* Measured charging current */
    float           battTemp_C;         /* Battery temperature */
    float           psuVoltage_V;       /* PSU input voltage */
    uint32_t        elapsedTime_s;      /* Total elapsed time (seconds) */
    float           chargedAh;          /* Ampere-hours delivered */
    uint8_t         progress_pct;       /* Estimated progress (0-100%) */
    uint16_t        pwmDuty_pct;        /* Current PWM duty cycle */
    bool            pulseActive;        /* Disulfation pulse currently active */
    bool            softStartActive;    /* Soft-start in progress */
} ChargerStatus_t;

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize charger module
 */
void Charger_Init(void);

/**
 * @brief  Main charger state machine tick - call every 10ms
 */
void Charger_Tick(void);

/**
 * @brief  Start charging with current parameters
 * @retval true if start was successful
 */
bool Charger_Start(void);

/**
 * @brief  Stop charging and return to idle
 */
void Charger_Stop(void);

/**
 * @brief  Pause charging (can be resumed)
 */
void Charger_Pause(void);

/**
 * @brief  Resume from paused state
 */
void Charger_Resume(void);

/**
 * @brief  Set charging mode
 * @param  mode  Charging mode to set
 */
void Charger_SetMode(ChargeMode_t mode);

/**
 * @brief  Get current charger status
 * @retval Pointer to status structure (read-only)
 */
const ChargerStatus_t* Charger_GetStatus(void);

/**
 * @brief  Get current charger parameters
 * @retval Pointer to parameters structure
 */
ChargerParams_t* Charger_GetParams(void);

/**
 * @brief  Apply updated parameters
 * @param  params  New parameters to apply
 */
void Charger_SetParams(const ChargerParams_t *params);

/**
 * @brief  Load factory default parameters
 */
void Charger_LoadDefaults(void);

/**
 * @brief  Get human-readable state string
 * @param  state  Charger state
 * @retval String representation
 */
const char* Charger_GetStateString(ChargerState_t state);

/**
 * @brief  Get human-readable mode string
 * @param  mode  Charging mode
 * @retval String representation
 */
const char* Charger_GetModeString(ChargeMode_t mode);

/**
 * @brief  Clear specific fault(s)
 * @param  fault  Fault code(s) to clear
 */
void Charger_ClearFault(FaultCode_t fault);

#ifdef __cplusplus
}
#endif

#endif /* CHARGER_H */
