/**
 ******************************************************************************
 * @file    sensor.h
 * @brief   Sensor conversion interface (voltage, current, temperature)
 ******************************************************************************
 */

#ifndef SENSOR_H
#define SENSOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize sensor module (calibration load)
 */
void Sensor_Init(void);

/**
 * @brief  Update all sensor readings - call every 10ms
 */
void Sensor_Update(void);

/**
 * @brief  Get battery voltage in Volts
 *         Conversion: ADC → voltage divider (20kΩ/10kΩ) → calibrated
 * @retval Battery voltage (V)
 */
float Sensor_GetBattVoltage(void);

/**
 * @brief  Get charging current in Amperes
 *         Conversion: ACS712-30A (66mV/A, 2.5V offset) → calibrated
 * @retval Charging current (A), positive = charging
 */
float Sensor_GetBattCurrent(void);

/**
 * @brief  Get battery/MOSFET temperature in Celsius
 *         Conversion: NTC 10kΩ Steinhart-Hart equation
 * @retval Temperature (°C)
 */
float Sensor_GetTemperature(void);

/**
 * @brief  Get PSU input voltage in Volts
 *         Conversion: ADC → voltage divider → calibrated
 * @retval PSU voltage (V)
 */
float Sensor_GetPSUVoltage(void);

/**
 * @brief  Set voltage calibration factor
 * @param  factor  Multiplier (default 1.0)
 */
void Sensor_SetVoltageCalFactor(float factor);

/**
 * @brief  Set current calibration factor
 * @param  factor  Multiplier (default 1.0)
 */
void Sensor_SetCurrentCalFactor(float factor);

/**
 * @brief  Set current zero offset (zero-current ADC reading)
 * @param  offset_V  Zero-current offset voltage (default 2.5V)
 */
void Sensor_SetCurrentZeroOffset(float offset_V);

/**
 * @brief  Get voltage calibration factor
 */
float Sensor_GetVoltageCalFactor(void);

/**
 * @brief  Get current calibration factor
 */
float Sensor_GetCurrentCalFactor(void);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_H */
