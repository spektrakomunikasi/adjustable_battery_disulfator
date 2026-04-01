/**
 ******************************************************************************
 * @file    sensor.c
 * @brief   Sensor conversion: voltage, current, temperature
 ******************************************************************************
 */

#include "sensor.h"
#include "adc.h"
#include "config.h"
#include <math.h>

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static float s_battVoltage_V  = 0.0f;
static float s_battCurrent_A  = 0.0f;
static float s_temperature_C  = 25.0f;
static float s_psuVoltage_V   = 0.0f;

static float s_voltCalFactor  = VBAT_CALIBRATION_FACTOR;
static float s_currCalFactor  = CURRENT_CALIBRATION_FACTOR;
static float s_currZeroOffset = ACS712_ZERO_OFFSET_V;   /* 2.5V for ±30A version */

/* ============================================================================
 * PRIVATE FUNCTIONS
 * ========================================================================== */

/**
 * @brief  Convert ADC value to voltage using voltage divider formula
 * @param  adcVal    12-bit ADC reading
 * @param  calFactor Calibration multiplier
 * @retval Actual voltage at the measurement point (before divider)
 */
static float ADC_ToVoltage_Divider(uint16_t adcVal, float calFactor)
{
    float adcVoltage = ((float)adcVal / ADC_MAX_VALUE) * ADC_VREF_V;
    float actualVoltage = adcVoltage * VBAT_DIVIDER_RATIO;
    return actualVoltage * calFactor;
}

/**
 * @brief  Convert ADC value to current using ACS712-30A characteristics
 *         ACS712-30A: sensitivity = 66mV/A, zero = 2.5V (Vcc/2)
 * @param  adcVal     12-bit ADC reading
 * @param  zeroOffset Zero-current offset voltage (V)
 * @param  calFactor  Calibration multiplier
 * @retval Current in Amperes (positive = charging)
 */
static float ADC_ToCurrent_ACS712(uint16_t adcVal, float zeroOffset, float calFactor)
{
    float adcVoltage = ((float)adcVal / ADC_MAX_VALUE) * ADC_VREF_V;
    float current = (adcVoltage - zeroOffset) / (ACS712_SENSITIVITY_MV_PER_A / 1000.0f);
    return current * calFactor;
}

/**
 * @brief  Convert NTC ADC value to temperature using Steinhart-Hart
 *         NTC in voltage divider: Vcc--[R_series]--[ADC pin]--[NTC]--GND
 * @param  adcVal  12-bit ADC reading
 * @retval Temperature in Celsius
 */
static float ADC_ToTemperature_NTC(uint16_t adcVal)
{
    /* Calculate NTC resistance from voltage divider */
    float adcVoltage = ((float)adcVal / ADC_MAX_VALUE) * ADC_VREF_V;

    /* Prevent division by zero */
    if (adcVoltage <= 0.0f || adcVoltage >= ADC_VREF_V) {
        return 25.0f;  /* Default safe value */
    }

    float ntcResistance = NTC_SERIES_R_OHM * (ADC_VREF_V / adcVoltage - 1.0f);

    /* Simplified Steinhart-Hart (Beta model):
     * 1/T = 1/T0 + (1/B) * ln(R/R0)
     * T in Kelvin */
    float steinhart;
    steinhart = ntcResistance / NTC_NOMINAL_R_OHM;          /* R/R0 */
    steinhart = logf(steinhart);                              /* ln(R/R0) */
    steinhart /= NTC_BETA_K;                                  /* 1/B * ln(R/R0) */
    steinhart += 1.0f / (NTC_NOMINAL_TEMP_C + 273.15f);     /* + 1/T0 */
    steinhart = 1.0f / steinhart;                             /* Kelvin */

    return steinhart - 273.15f;  /* Convert to Celsius */
}

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void Sensor_Init(void)
{
    s_voltCalFactor  = VBAT_CALIBRATION_FACTOR;
    s_currCalFactor  = CURRENT_CALIBRATION_FACTOR;
    s_currZeroOffset = ACS712_ZERO_OFFSET_V;
}

void Sensor_Update(void)
{
    uint16_t adcVbat = ADC_GetFiltered(ADC_CH_VBAT);
    uint16_t adcIbat = ADC_GetFiltered(ADC_CH_IBAT);
    uint16_t adcTemp = ADC_GetFiltered(ADC_CH_TEMP);
    uint16_t adcVpsu = ADC_GetFiltered(ADC_CH_VPSU);

    s_battVoltage_V = ADC_ToVoltage_Divider(adcVbat, s_voltCalFactor);
    s_battCurrent_A = ADC_ToCurrent_ACS712(adcIbat, s_currZeroOffset, s_currCalFactor);
    s_temperature_C = ADC_ToTemperature_NTC(adcTemp);
    s_psuVoltage_V  = ADC_ToVoltage_Divider(adcVpsu, 1.0f);  /* PSU also uses voltage divider */

    /* Clamp negative current readings to zero (not discharging) */
    if (s_battCurrent_A < 0.0f) s_battCurrent_A = 0.0f;
}

float Sensor_GetBattVoltage(void)  { return s_battVoltage_V; }
float Sensor_GetBattCurrent(void)  { return s_battCurrent_A; }
float Sensor_GetTemperature(void)  { return s_temperature_C; }
float Sensor_GetPSUVoltage(void)   { return s_psuVoltage_V;  }

void  Sensor_SetVoltageCalFactor(float factor)    { s_voltCalFactor  = factor; }
void  Sensor_SetCurrentCalFactor(float factor)    { s_currCalFactor  = factor; }
void  Sensor_SetCurrentZeroOffset(float offset_V) { s_currZeroOffset = offset_V; }
float Sensor_GetVoltageCalFactor(void)            { return s_voltCalFactor; }
float Sensor_GetCurrentCalFactor(void)            { return s_currCalFactor; }
