/**
 ******************************************************************************
 * @file    pwm.c
 * @brief   TL494 PWM control via TIM1_CH1 (STM32F103C8T6)
 *          Normal switching: 20kHz
 *          Disulfation pulse: 3-10kHz (adjustable)
 ******************************************************************************
 */

#include "pwm.h"
#include "config.h"
#include "main.h"

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static TIM_HandleTypeDef htim1;
static uint8_t  s_currentDuty    = 0;
static bool     s_pwmEnabled     = false;
static uint32_t s_normalPeriod   = 0;   /* Normal 20kHz period (timer counts) */

/* ============================================================================
 * PRIVATE HELPERS
 * ========================================================================== */

/**
 * @brief  Calculate timer ARR (auto-reload) value for desired frequency
 * @param  freq_hz  Desired PWM frequency
 * @retval ARR value (period - 1)
 */
static uint32_t FreqToARR(uint32_t freq_hz)
{
    /* TIM1 clock: SYSCLK = 72MHz (APB2 not divided)
     * Prescaler: set to give 1MHz timer clock → PSC = 71
     * ARR = (1MHz / freq) - 1 */
    return (1000000UL / freq_hz) - 1;
}

/**
 * @brief  Calculate CCR (compare) value for duty cycle
 * @param  duty_pct  Duty cycle (0-100)
 * @param  arr       Current ARR value
 * @retval CCR value
 */
static uint32_t DutyToCCR(uint8_t duty_pct, uint32_t arr)
{
    return ((uint32_t)duty_pct * (arr + 1)) / 100;
}

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void PWM_Init(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    TIM_OC_InitTypeDef sConfigOC = {0};

    __HAL_RCC_TIM1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* Configure PA8 as TIM1_CH1 alternate function */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin       = GPIO_PIN_8;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Speed     = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* Timer base: PSC=71 → 1MHz timer clock; ARR for 20kHz */
    s_normalPeriod = FreqToARR(PWM_FREQUENCY_HZ);

    htim1.Instance               = TIM1;
    htim1.Init.Prescaler         = 71;            /* 72MHz / (71+1) = 1MHz */
    htim1.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim1.Init.Period            = s_normalPeriod; /* 1MHz / 20kHz - 1 = 49 */
    htim1.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_PWM_Init(&htim1);

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig);

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig);

    sConfigOC.OCMode       = TIM_OCMODE_PWM1;
    sConfigOC.Pulse        = 0;   /* Start at 0% duty */
    sConfigOC.OCPolarity   = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCNPolarity  = TIM_OCNPOLARITY_HIGH;
    sConfigOC.OCFastMode   = TIM_OCFAST_DISABLE;
    sConfigOC.OCIdleState  = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1);

    /* Enable TIM1 output (required for advanced timer) */
    __HAL_TIM_MOE_ENABLE(&htim1);

    s_currentDuty = 0;
    s_pwmEnabled  = false;
}

void PWM_SetDuty(uint8_t duty_pct)
{
    /* Clamp to safe range */
    if (duty_pct > PWM_MAX_DUTY_PCT) duty_pct = PWM_MAX_DUTY_PCT;
    if (duty_pct < PWM_MIN_DUTY_PCT && duty_pct != 0) duty_pct = PWM_MIN_DUTY_PCT;

    s_currentDuty = duty_pct;

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim1);
    uint32_t ccr = DutyToCCR(duty_pct, arr);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, ccr);
}

uint8_t PWM_GetDuty(void)
{
    return s_currentDuty;
}

void PWM_Enable(void)
{
    if (!s_pwmEnabled) {
        HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
        s_pwmEnabled = true;
    }
}

void PWM_Disable(void)
{
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
    /* Force output low */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin  = GPIO_PIN_8;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

    s_pwmEnabled  = false;
    s_currentDuty = 0;
}

bool PWM_IsEnabled(void)
{
    return s_pwmEnabled;
}

void PWM_SetPulseFrequency(uint32_t freq_hz)
{
    /* Clamp to valid disulfation range */
    if (freq_hz < (PULSE_FREQ_MIN_KHZ * 1000UL)) freq_hz = PULSE_FREQ_MIN_KHZ * 1000UL;
    if (freq_hz > (PULSE_FREQ_MAX_KHZ * 1000UL)) freq_hz = PULSE_FREQ_MAX_KHZ * 1000UL;

    uint32_t newARR = FreqToARR(freq_hz);
    __HAL_TIM_SET_AUTORELOAD(&htim1, newARR);
    /* Re-apply current duty at new period */
    PWM_SetDuty(s_currentDuty);
}

void PWM_RestoreNormalFrequency(void)
{
    __HAL_TIM_SET_AUTORELOAD(&htim1, s_normalPeriod);
    PWM_SetDuty(s_currentDuty);
}

void PWM_RampTo(uint8_t targetDuty, uint32_t rampTimeMs)
{
    uint8_t startDuty = s_currentDuty;
    if (targetDuty == startDuty) return;

    int16_t diff = (int16_t)targetDuty - (int16_t)startDuty;
    uint32_t steps = (diff < 0) ? (uint32_t)(-diff) : (uint32_t)diff;
    if (steps == 0) return;

    uint32_t delayPerStep = rampTimeMs / steps;
    if (delayPerStep < 1) delayPerStep = 1;

    for (uint32_t i = 0; i <= steps; i++) {
        uint8_t duty = (uint8_t)(startDuty + (diff * (int32_t)i) / (int32_t)steps);
        PWM_SetDuty(duty);
        HAL_Delay(delayPerStep);
    }
}
