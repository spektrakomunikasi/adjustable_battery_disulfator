/**
 ******************************************************************************
 * @file    pwm.h
 * @brief   TL494 PWM control interface
 ******************************************************************************
 */

#ifndef PWM_H
#define PWM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize PWM timer for TL494 control
 *         Uses TIM1_CH1 at 20kHz
 */
void PWM_Init(void);

/**
 * @brief  Set PWM duty cycle
 * @param  duty_pct  Duty cycle percentage (0-95)
 */
void PWM_SetDuty(uint8_t duty_pct);

/**
 * @brief  Get current PWM duty cycle
 * @retval Current duty cycle (0-95)
 */
uint8_t PWM_GetDuty(void);

/**
 * @brief  Enable PWM output
 */
void PWM_Enable(void);

/**
 * @brief  Disable PWM output (output stays low = MOSFET off)
 */
void PWM_Disable(void);

/**
 * @brief  Check if PWM is currently enabled
 * @retval true if PWM is running
 */
bool PWM_IsEnabled(void);

/**
 * @brief  Set PWM frequency for disulfation pulse
 * @param  freq_hz  Desired frequency in Hz (3000-10000)
 */
void PWM_SetPulseFrequency(uint32_t freq_hz);

/**
 * @brief  Restore normal switching frequency (20kHz)
 */
void PWM_RestoreNormalFrequency(void);

/**
 * @brief  Perform gradual PWM ramp from current to target duty
 * @param  targetDuty  Target duty cycle (%)
 * @param  rampTimeMs  Total ramp duration (ms)
 */
void PWM_RampTo(uint8_t targetDuty, uint32_t rampTimeMs);

#ifdef __cplusplus
}
#endif

#endif /* PWM_H */
