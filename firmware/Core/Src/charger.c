/**
 ******************************************************************************
 * @file    charger.c
 * @brief   Battery charger state machine implementation
 *          Supports: CC, Disulfation (CC+Pulse), Float Equalization modes
 ******************************************************************************
 */

#include "charger.h"
#include "config.h"
#include "pwm.h"
#include "sensor.h"
#include "safety.h"
#include "lcd.h"
#include "uart.h"
#include "main.h"
#include <string.h>

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static ChargerStatus_t  s_status;
static ChargerParams_t  s_params;

static uint32_t s_stateEntryTick    = 0;    /* Tick when current state was entered */
static uint32_t s_lastPulseTick     = 0;    /* Last pulse injection time */
static uint32_t s_lastChargeTick    = 0;    /* For Ah calculation */
static uint32_t s_elapsedSec        = 0;    /* Total elapsed charging seconds */
static uint32_t s_chargeHoldTick    = 0;    /* For "charge complete hold" detection */
static float    s_softStartTarget   = 0.0f; /* Target duty for soft-start */
static uint8_t  s_softStartDuty     = 0;    /* Current soft-start duty */

/* ============================================================================
 * PRIVATE FUNCTION PROTOTYPES
 * ========================================================================== */
static void EnterState(ChargerState_t newState);
static void RunSoftStart(void);
static void RunChargingCC(void);
static void RunDisulfationPulse(void);
static void RunFloatEqualization(void);
static uint8_t CalcTargetDutyForCurrent(float targetCurrent_A, float targetVoltage_V);
static uint8_t EstimateProgress(void);
static void UpdateAmpereHours(void);

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void Charger_Init(void)
{
    memset(&s_status, 0, sizeof(s_status));
    s_status.state = CHARGER_STATE_IDLE;
    s_status.mode  = s_params.mode;
    PWM_Disable();
}

void Charger_LoadDefaults(void)
{
    s_params.battCapacity_Ah = BATT_CAPACITY_DEFAULT_AH;
    s_params.chargeCurrent_A = CHARGE_CURRENT_DEFAULT_A;
    s_params.targetVoltage_V = TARGET_VOLTAGE_DEFAULT_V;
    s_params.floatVoltage_V  = FLOAT_VOLTAGE_DEFAULT_V;
    s_params.pulseFreq_kHz   = PULSE_FREQ_DEFAULT_KHZ;
    s_params.pulseInterval_s = PULSE_INTERVAL_DEFAULT_S;
    s_params.pulseWidth_pct  = PULSE_WIDTH_DEFAULT_PCT;
    s_params.tempThreshold_C = TEMP_THRESHOLD_DEFAULT_C;
    s_params.timeout_hr      = CHARGE_TIMEOUT_DEFAULT_HR;
    s_params.softStartTime_s = SOFTSTART_TIME_DEFAULT_S;
    s_params.mode            = CHARGE_MODE_CC;
}

void Charger_Tick(void)
{
    /* Always update live sensor readings in status */
    s_status.battVoltage_V  = Sensor_GetBattVoltage();
    s_status.battCurrent_A  = Sensor_GetBattCurrent();
    s_status.battTemp_C     = Sensor_GetTemperature();
    s_status.psuVoltage_V   = Sensor_GetPSUVoltage();

    switch (s_status.state)
    {
        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_IDLE:
            /* Nothing to do, waiting for Charger_Start() */
            PWM_Disable();
            break;

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_BATT_CHECK:
        {
            uint32_t elapsed = HAL_GetTick() - s_stateEntryTick;
            if (elapsed < BATT_DETECT_DELAY_MS) break;  /* Wait for stable reading */

            /* Check battery voltage */
            if (s_status.battVoltage_V < BATT_REVERSE_VOLTAGE_V) {
                s_status.faultCode = FAULT_REVERSE_POLARITY;
                EnterState(CHARGER_STATE_FAULT);
                break;
            }
            if (s_status.battVoltage_V < BATT_LOW_VOLTAGE_V) {
                s_status.faultCode = FAULT_LOW_VOLTAGE;
                EnterState(CHARGER_STATE_FAULT);
                break;
            }
            if (!Safety_IsPSUVoltageOK()) {
                s_status.faultCode = FAULT_PSU_UNDERVOLTAGE;
                EnterState(CHARGER_STATE_FAULT);
                break;
            }

            /* Battery OK, proceed to soft-start */
            s_softStartDuty = 0;
            s_softStartTarget = (float)CalcTargetDutyForCurrent(
                (float)s_params.chargeCurrent_A, s_params.targetVoltage_V);
            EnterState(CHARGER_STATE_SOFTSTART);
            break;
        }

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_SOFTSTART:
            RunSoftStart();
            break;

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_CHARGING:
            UpdateAmpereHours();
            s_status.progress_pct = EstimateProgress();

            switch (s_params.mode) {
                case CHARGE_MODE_CC:
                    RunChargingCC();
                    break;
                case CHARGE_MODE_DISULFATION:
                    RunChargingCC();
                    RunDisulfationPulse();
                    break;
                case CHARGE_MODE_FLOAT:
                    RunFloatEqualization();
                    break;
                default:
                    RunChargingCC();
                    break;
            }

            /* Check timeout */
            if ((s_elapsedSec / 3600) >= s_params.timeout_hr) {
                s_status.faultCode = FAULT_TIMEOUT;
                EnterState(CHARGER_STATE_FAULT);
                break;
            }

            /* Elapsed time counter (seconds) */
            if ((HAL_GetTick() - s_lastChargeTick) >= 1000) {
                s_lastChargeTick = HAL_GetTick();
                s_elapsedSec++;
                s_status.elapsedTime_s = s_elapsedSec;
            }
            break;

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_PULSING:
            /* High-frequency disulfation pulse - handled in RunDisulfationPulse */
            RunDisulfationPulse();
            break;

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_FLOAT:
            RunFloatEqualization();
            UpdateAmpereHours();
            break;

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_COMPLETE:
            PWM_Disable();
            /* Stay in complete state until user resets */
            break;

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_FAULT:
            PWM_Disable();
            Safety_EmergencyShutdown();
            break;

        /* ------------------------------------------------------------------ */
        case CHARGER_STATE_PAUSED:
            PWM_Disable();
            break;

        default:
            break;
    }

    s_status.mode = s_params.mode;
}

bool Charger_Start(void)
{
    if (s_status.state != CHARGER_STATE_IDLE &&
        s_status.state != CHARGER_STATE_COMPLETE) {
        return false;
    }

    /* Reset counters */
    s_elapsedSec      = 0;
    s_status.chargedAh = 0.0f;
    s_status.faultCode = FAULT_NONE;
    s_lastChargeTick   = HAL_GetTick();
    s_lastPulseTick    = HAL_GetTick();

    EnterState(CHARGER_STATE_BATT_CHECK);
    UART_Print("Charger started\r\n");
    return true;
}

void Charger_Stop(void)
{
    PWM_Disable();
    PWM_SetDuty(0);
    EnterState(CHARGER_STATE_IDLE);
    UART_Print("Charger stopped\r\n");
}

void Charger_Pause(void)
{
    if (s_status.state == CHARGER_STATE_CHARGING ||
        s_status.state == CHARGER_STATE_FLOAT    ||
        s_status.state == CHARGER_STATE_PULSING) {
        PWM_Disable();
        s_status.state = CHARGER_STATE_PAUSED;
    }
}

void Charger_Resume(void)
{
    if (s_status.state == CHARGER_STATE_PAUSED) {
        PWM_Enable();
        s_status.state = CHARGER_STATE_CHARGING;
    }
}

void Charger_SetMode(ChargeMode_t mode)
{
    s_params.mode = mode;
    s_status.mode = mode;
}

const ChargerStatus_t* Charger_GetStatus(void)
{
    return &s_status;
}

ChargerParams_t* Charger_GetParams(void)
{
    return &s_params;
}

void Charger_SetParams(const ChargerParams_t *params)
{
    if (params != NULL) {
        memcpy(&s_params, params, sizeof(ChargerParams_t));
        s_status.mode = s_params.mode;
    }
}

void Charger_ClearFault(FaultCode_t fault)
{
    s_status.faultCode &= ~fault;
    if (s_status.faultCode == FAULT_NONE && s_status.state == CHARGER_STATE_FAULT) {
        EnterState(CHARGER_STATE_IDLE);
    }
}

const char* Charger_GetStateString(ChargerState_t state)
{
    switch (state) {
        case CHARGER_STATE_IDLE:       return "IDLE";
        case CHARGER_STATE_BATT_CHECK: return "BATT CHECK";
        case CHARGER_STATE_SOFTSTART:  return "SOFT START";
        case CHARGER_STATE_CHARGING:   return "CHARGING";
        case CHARGER_STATE_PULSING:    return "PULSING";
        case CHARGER_STATE_FLOAT:      return "FLOAT";
        case CHARGER_STATE_COMPLETE:   return "COMPLETE";
        case CHARGER_STATE_FAULT:      return "FAULT";
        case CHARGER_STATE_PAUSED:     return "PAUSED";
        default:                       return "UNKNOWN";
    }
}

const char* Charger_GetModeString(ChargeMode_t mode)
{
    switch (mode) {
        case CHARGE_MODE_CC:          return "CC";
        case CHARGE_MODE_DISULFATION: return "DISULF";
        case CHARGE_MODE_FLOAT:       return "FLOAT";
        default:                      return "---";
    }
}

/* ============================================================================
 * PRIVATE FUNCTIONS
 * ========================================================================== */

/**
 * @brief  Enter a new state (records entry timestamp)
 */
static void EnterState(ChargerState_t newState)
{
    s_status.state = newState;
    s_stateEntryTick = HAL_GetTick();
    s_status.softStartActive = (newState == CHARGER_STATE_SOFTSTART);
}

/**
 * @brief  Soft-start: gradually ramp PWM duty from 0 to target
 */
static void RunSoftStart(void)
{
    uint32_t elapsed = HAL_GetTick() - s_stateEntryTick;
    uint32_t rampDuration = (uint32_t)s_params.softStartTime_s * 1000;

    /* Calculate duty based on elapsed time */
    if (elapsed >= rampDuration) {
        s_softStartDuty = (uint8_t)s_softStartTarget;
        PWM_SetDuty(s_softStartDuty);
        PWM_Enable();
        EnterState(CHARGER_STATE_CHARGING);
        return;
    }

    /* Linear interpolation: duty = target * (elapsed / rampDuration) */
    s_softStartDuty = (uint8_t)((s_softStartTarget * elapsed) / rampDuration);
    PWM_SetDuty(s_softStartDuty);
    PWM_Enable();
    s_status.pwmDuty_pct = s_softStartDuty;
}

/**
 * @brief  Constant current charging with PI controller
 */
static void RunChargingCC(void)
{
    float targetI = (float)s_params.chargeCurrent_A;
    float measuredI = s_status.battCurrent_A;
    float measuredV = s_status.battVoltage_V;

    /* Simple proportional control: increase/decrease PWM to regulate current */
    static float integral = 0.0f;
    static uint32_t lastTick = 0;

    uint32_t now = HAL_GetTick();
    if ((now - lastTick) < 10) return;  /* Run at 10ms intervals */
    lastTick = now;

    float error = targetI - measuredI;
    integral += error * 0.01f;          /* Ki = 0.01 (integrator term) */

    /* Clamp integral to prevent windup */
    if (integral > PWM_MAX_DUTY_PCT)  integral = PWM_MAX_DUTY_PCT;
    if (integral < PWM_MIN_DUTY_PCT)  integral = PWM_MIN_DUTY_PCT;

    float Kp = 0.5f;
    float newDuty = (float)PWM_GetDuty() + (Kp * error) + integral;

    /* Clamp to safe range */
    if (newDuty > PWM_MAX_DUTY_PCT) newDuty = PWM_MAX_DUTY_PCT;
    if (newDuty < PWM_MIN_DUTY_PCT) newDuty = PWM_MIN_DUTY_PCT;

    /* Reduce duty if voltage exceeds target */
    if (measuredV >= s_params.targetVoltage_V) {
        /* Voltage reached - reduce current (CV transition) */
        newDuty *= 0.98f;
        integral = 0.0f;

        /* Check for charge completion */
        if (measuredI < ((float)s_params.chargeCurrent_A * 0.1f)) {
            /* Current dropped to 10% of target = charge complete */
            if (s_chargeHoldTick == 0) {
                s_chargeHoldTick = HAL_GetTick();
            } else if ((HAL_GetTick() - s_chargeHoldTick) >= CHARGE_COMPLETE_HOLD_MS) {
                /* Charge is truly complete */
                if (s_params.mode == CHARGE_MODE_CC ||
                    s_params.mode == CHARGE_MODE_DISULFATION) {
                    EnterState(CHARGER_STATE_COMPLETE);
                    return;
                }
            }
        } else {
            s_chargeHoldTick = 0;
        }
    } else {
        s_chargeHoldTick = 0;
    }

    PWM_SetDuty((uint8_t)newDuty);
    s_status.pwmDuty_pct = (uint8_t)newDuty;
}

/**
 * @brief  Disulfation pulse injection (high-frequency, short burst)
 */
static void RunDisulfationPulse(void)
{
    uint32_t now = HAL_GetTick();
    uint32_t intervalMs = (uint32_t)s_params.pulseInterval_s * 1000;

    if (!s_status.pulseActive) {
        /* Check if it's time for a pulse */
        if ((now - s_lastPulseTick) >= intervalMs) {
            /* Start pulse burst */
            s_status.pulseActive = true;
            s_lastPulseTick = now;

            /* Set high-frequency pulse mode on TL494 */
            PWM_SetPulseFrequency((uint32_t)s_params.pulseFreq_kHz * 1000);
            PWM_SetDuty(s_params.pulseWidth_pct);
        }
    } else {
        /* Pulse is active - check if burst duration elapsed */
        if ((now - s_lastPulseTick) >= DISULF_PULSE_DURATION_MS) {
            /* End pulse burst */
            s_status.pulseActive = false;
            PWM_RestoreNormalFrequency();
            /* Restore previous duty based on current target */
            uint8_t restoreDuty = CalcTargetDutyForCurrent(
                (float)s_params.chargeCurrent_A, s_params.targetVoltage_V);
            PWM_SetDuty(restoreDuty);
        }
    }
}

/**
 * @brief  Float equalization mode - low-voltage constant voltage
 */
static void RunFloatEqualization(void)
{
    float measuredV = s_status.battVoltage_V;
    float targetV   = s_params.floatVoltage_V;

    /* Regulate voltage to float target */
    static uint32_t lastTick = 0;
    uint32_t now = HAL_GetTick();
    if ((now - lastTick) < 10) return;
    lastTick = now;

    float error = targetV - measuredV;
    float Kp = 1.0f;
    float newDuty = (float)PWM_GetDuty() + (Kp * error);

    if (newDuty > PWM_MAX_DUTY_PCT) newDuty = PWM_MAX_DUTY_PCT;
    if (newDuty < PWM_MIN_DUTY_PCT) newDuty = PWM_MIN_DUTY_PCT;

    PWM_SetDuty((uint8_t)newDuty);
    PWM_Enable();
    s_status.pwmDuty_pct = (uint8_t)newDuty;

    /* Float mode: gentle pulse every 10 seconds */
    uint32_t pulseCheckTick = HAL_GetTick();
    if ((pulseCheckTick - s_lastPulseTick) >= FLOAT_PULSE_INTERVAL_MS) {
        s_lastPulseTick = pulseCheckTick;
        /* Brief single pulse at float voltage */
        PWM_SetPulseFrequency(1000);  /* 1kHz gentle pulse */
        PWM_SetDuty(20);
        HAL_Delay(50);               /* 50ms brief pulse */
        PWM_RestoreNormalFrequency();
    }
}

/**
 * @brief  Calculate approximate PWM duty for desired charging current
 *         This is an open-loop estimate; closed-loop PI corrects it in real time
 * @param  targetCurrent_A   Desired current in Amperes
 * @param  targetVoltage_V   Target voltage
 * @retval Initial duty cycle estimate (%)
 */
static uint8_t CalcTargetDutyForCurrent(float targetCurrent_A, float targetVoltage_V)
{
    /* Rough estimate: duty ≈ (Vbat / Vpsu) × 100 + current_correction
     * For a 12-15V PSU driving to 14.4V with 15A through inductor:
     * duty ≈ 60-80% range typically */
    float psuV = Sensor_GetPSUVoltage();
    if (psuV < 12.0f) psuV = PSU_NOMINAL_VOLTAGE_V;

    float duty = (targetVoltage_V / psuV) * 100.0f;
    duty += (targetCurrent_A / CHARGE_CURRENT_MAX_A) * 10.0f;  /* Small current bias */

    if (duty > PWM_MAX_DUTY_PCT) duty = PWM_MAX_DUTY_PCT;
    if (duty < 20.0f) duty = 20.0f;

    return (uint8_t)duty;
}

/**
 * @brief  Estimate charging progress as percentage
 */
static uint8_t EstimateProgress(void)
{
    /* Estimate: charged Ah / battery capacity * 100
     * Assume battery starts at ~40% (typical discharged)
     * so start SOC ≈ 40%, end SOC = 100%, progress = (chargedAh / (0.6 * capacity)) * 100 */
    float targetAh = (float)s_params.battCapacity_Ah * 0.6f;
    if (targetAh < 1.0f) targetAh = 1.0f;

    float pct = (s_status.chargedAh / targetAh) * 100.0f;
    if (pct > 100.0f) pct = 100.0f;
    if (pct < 0.0f)   pct = 0.0f;

    return (uint8_t)pct;
}

/**
 * @brief  Integrate current to calculate Ah delivered
 *         Call every 10ms
 */
static void UpdateAmpereHours(void)
{
    static uint32_t lastTick = 0;
    uint32_t now = HAL_GetTick();
    float dt_hours = (float)(now - lastTick) / 3600000.0f;
    lastTick = now;

    if (s_status.battCurrent_A > 0.0f) {
        s_status.chargedAh += s_status.battCurrent_A * dt_hours;
    }
}
