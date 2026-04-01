/**
 ******************************************************************************
 * @file    safety.c
 * @brief   Protection and safety monitoring
 *          OCP (<10ms), OVP, OTP, reverse polarity, PSU monitoring
 ******************************************************************************
 */

#include "safety.h"
#include "config.h"
#include "sensor.h"
#include "pwm.h"
#include "main.h"

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static FaultCode_t s_lastFault = FAULT_NONE;
static IWDG_HandleTypeDef hiwdg;

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void Safety_Init(void)
{
    s_lastFault = FAULT_NONE;

    /* Configure fault input pin (hardware OCP signal from comparator/gate driver) */
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();

    gpio.Pin  = FAULT_INPUT_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;  /* Active low fault signal */
    HAL_GPIO_Init(FAULT_INPUT_PORT, &gpio);

    /* Configure reverse polarity detection pin */
    gpio.Pin  = REVERSE_DETECT_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(REVERSE_DETECT_PORT, &gpio);
}

FaultCode_t Safety_Check(void)
{
    float voltage = Sensor_GetBattVoltage();
    float current = Sensor_GetBattCurrent();
    float temp    = Sensor_GetTemperature();
    float psuV    = Sensor_GetPSUVoltage();

    FaultCode_t fault = FAULT_NONE;

    /* 1. Hardware fault pin (IR2104 SD signal / external comparator) */
    if (HAL_GPIO_ReadPin(FAULT_INPUT_PORT, FAULT_INPUT_PIN) == GPIO_PIN_RESET) {
        fault |= FAULT_HARDWARE;
    }

    /* 2. Over-current protection: >35A → immediate shutdown */
    if (current > OCP_THRESHOLD_A) {
        fault |= FAULT_OVERCURRENT;
    }

    /* 3. Over-voltage protection: >15V */
    if (voltage > OVP_THRESHOLD_V) {
        fault |= FAULT_OVERVOLTAGE;
    }

    /* 4. Reverse polarity: battery connected backwards */
    if (Safety_IsReversePolarity()) {
        fault |= FAULT_REVERSE_POLARITY;
    }

    /* 5. PSU under-voltage: switching PSU output too low
     * The psuV > 1.0f guard filters out disconnected sensor or invalid ADC
     * readings (near-zero), avoiding false positives on startup */
    if (psuV < PSU_UNDERVOLTAGE_V && psuV > 1.0f) {
        fault |= FAULT_PSU_UNDERVOLTAGE;
    }

    /* 6. PSU over-voltage */
    if (psuV > PSU_OVERVOLTAGE_V) {
        fault |= FAULT_PSU_OVERVOLTAGE;
    }

    /* Store last fault */
    if (fault != FAULT_NONE) {
        s_lastFault = fault;
    }

    return fault;
}

void Safety_EmergencyShutdown(void)
{
    /* Immediately disable PWM - MOSFET gate goes low */
    PWM_Disable();
    PWM_SetDuty(0);

    /* Force fault input GPIO low to disable IR2104 */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = FAULT_INPUT_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(FAULT_INPUT_PORT, &gpio);
    HAL_GPIO_WritePin(FAULT_INPUT_PORT, FAULT_INPUT_PIN, GPIO_PIN_RESET);
}

bool Safety_IsReversePolarity(void)
{
    /* Reverse polarity detected by dedicated input pin (from comparator circuit) */
    return (HAL_GPIO_ReadPin(REVERSE_DETECT_PORT, REVERSE_DETECT_PIN) == GPIO_PIN_SET);
}

bool Safety_IsPSUVoltageOK(void)
{
    float psuV = Sensor_GetPSUVoltage();
    return (psuV >= PSU_INPUT_MIN_V && psuV <= PSU_INPUT_MAX_V);
}

bool Safety_IsBatteryVoltageOK(void)
{
    float battV = Sensor_GetBattVoltage();
    return (battV >= BATT_LOW_VOLTAGE_V && battV < OVP_THRESHOLD_V);
}

bool Safety_IsTemperatureOK(float threshold_C)
{
    float temp = Sensor_GetTemperature();
    return (temp < threshold_C);
}

void Safety_WatchdogEnable(void)
{
    hiwdg.Instance       = IWDG;
    hiwdg.Init.Prescaler = IWDG_PRESCALER;
    hiwdg.Init.Reload    = IWDG_RELOAD_VALUE;
    HAL_IWDG_Init(&hiwdg);
}

void Safety_WatchdogRefresh(void)
{
    HAL_IWDG_Refresh(&hiwdg);
}

FaultCode_t Safety_GetLastFault(void)
{
    return s_lastFault;
}

const char* Safety_GetFaultString(FaultCode_t fault)
{
    if (fault & FAULT_OVERCURRENT)      return MSG_OVERCURRENT;
    if (fault & FAULT_OVERVOLTAGE)      return MSG_OVERVOLTAGE;
    if (fault & FAULT_OVERTEMPERATURE)  return MSG_OVERTEMP;
    if (fault & FAULT_REVERSE_POLARITY) return MSG_REVERSE_POL;
    if (fault & FAULT_LOW_VOLTAGE)      return MSG_LOW_VOLTAGE;
    if (fault & FAULT_TIMEOUT)          return MSG_TIMEOUT;
    if (fault & FAULT_PSU_UNDERVOLTAGE) return "PSU LOW V   ";
    if (fault & FAULT_PSU_OVERVOLTAGE)  return "PSU HIGH V  ";
    if (fault & FAULT_HARDWARE)         return "HW FAULT    ";
    return "FAULT       ";
}
