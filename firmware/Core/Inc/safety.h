/**
 ******************************************************************************
 * @file    safety.h
 * @brief   Protection and safety monitoring interface
 ******************************************************************************
 */

#ifndef SAFETY_H
#define SAFETY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "charger.h"

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize safety monitoring module
 */
void Safety_Init(void);

/**
 * @brief  Run safety checks - call every SAFETY_CHECK_INTERVAL_MS
 *         Checks: OCP, OVP, OTP, reverse polarity, low voltage, PSU health
 * @retval Active fault code (FAULT_NONE if all OK)
 */
FaultCode_t Safety_Check(void);

/**
 * @brief  Immediate hardware shutdown (disable PWM, open MOSFET)
 *         Called on critical fault - bypasses all software control
 */
void Safety_EmergencyShutdown(void);

/**
 * @brief  Check if reverse polarity is detected
 * @retval true if reverse polarity
 */
bool Safety_IsReversePolarity(void);

/**
 * @brief  Check if PSU voltage is within safe range
 * @retval true if PSU voltage is OK
 */
bool Safety_IsPSUVoltageOK(void);

/**
 * @brief  Check if battery voltage is in valid range to start charging
 * @retval true if battery voltage is acceptable
 */
bool Safety_IsBatteryVoltageOK(void);

/**
 * @brief  Check if temperature is below threshold
 * @param  threshold_C  User-configured temperature threshold
 * @retval true if temperature is safe
 */
bool Safety_IsTemperatureOK(float threshold_C);

/**
 * @brief  Enable hardware watchdog timer
 */
void Safety_WatchdogEnable(void);

/**
 * @brief  Refresh (pet) watchdog timer - call in main loop
 */
void Safety_WatchdogRefresh(void);

/**
 * @brief  Get last fault code
 * @retval Most recently detected fault
 */
FaultCode_t Safety_GetLastFault(void);

/**
 * @brief  Get human-readable fault description
 * @param  fault  Fault code
 * @retval String description of fault
 */
const char* Safety_GetFaultString(FaultCode_t fault);

#ifdef __cplusplus
}
#endif

#endif /* SAFETY_H */
