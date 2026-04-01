/**
 ******************************************************************************
 * @file    main.c
 * @brief   Entry point and main state machine
 *          Adjustable Battery Disulfator - STM32F103C8T6
 *          Power Supply: Switching PSU 12V-15V / 50A
 ******************************************************************************
 *
 * SYSTEM OVERVIEW:
 *   - Input:    Switching PSU 12-15V DC / 50A (e.g., Mean Well RSP-500-15)
 *   - Output:   0-14.8V DC, up to 30A charging current
 *   - Battery:  12V lead-acid, 7Ah to 100Ah
 *   - Control:  STM32F103C8T6 @ 72MHz
 *   - PWM:      TIM1_CH1 → TL494 → IR2104 → 60N60 MOSFET
 *
 * MAIN LOOP TIMING:
 *   - 10ms:  ADC update, button scan, safety check
 *   - 50ms:  Menu processing
 *   - 100ms: UART telemetry
 *   - 1000ms: LCD display update, elapsed time counter
 *
 ******************************************************************************
 */

#include "main.h"
#include "config.h"
#include "adc.h"
#include "pwm.h"
#include "sensor.h"
#include "safety.h"
#include "charger.h"
#include "lcd.h"
#include "button.h"
#include "menu.h"
#include "eeprom.h"
#include "uart.h"

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static uint32_t tick_10ms  = 0;
static uint32_t tick_50ms  = 0;
static uint32_t tick_100ms = 0;
static uint32_t tick_1000ms = 0;

/* ============================================================================
 * PRIVATE FUNCTION PROTOTYPES
 * ========================================================================== */
static void SystemClock_Config(void);
static void GPIO_Init(void);
static void StatusLED_Update(void);
static void HandleButtonEvents(void);

/* ============================================================================
 * MAIN ENTRY POINT
 * ========================================================================== */

/**
 * @brief  Application entry point
 */
int main(void)
{
    /* HAL initialization */
    HAL_Init();

    /* Configure system clock to 72MHz */
    SystemClock_Config();

    /* Initialize GPIO (LEDs, buzzer) */
    GPIO_Init();

    /* Initialize peripherals */
    ADC_Init();
    PWM_Init();

    /* Initialize modules */
    Sensor_Init();
    Safety_Init();
    Safety_WatchdogEnable();

    /* Initialize UART debug interface */
    UART_Init();
    UART_PrintBanner();

    /* Initialize LCD display */
    LCD_Init();
    LCD_ShowSplash();
    HAL_Delay(2000);

    /* Initialize button input */
    Button_Init();

    /* Load settings from flash */
    StoredConfig_t cfg;
    if (EEPROM_Init() && EEPROM_LoadConfig(&cfg)) {
        Charger_SetParams(&cfg.params);
        Sensor_SetVoltageCalFactor(cfg.voltCalFactor);
        Sensor_SetCurrentCalFactor(cfg.currCalFactor);
        Sensor_SetCurrentZeroOffset(cfg.currZeroOffset);
        UART_Print("Settings loaded from flash\r\n");
    } else {
        Charger_LoadDefaults();
        UART_Print("Using factory defaults\r\n");
    }

    /* Initialize charger and menu */
    Charger_Init();
    Menu_Init();

    /* Start ADC sampling */
    ADC_StartSampling();

    UART_Print("System ready. Battery disulfator online.\r\n");
    LCD_Clear();

    /* ======================================================================
     * MAIN LOOP
     * ==================================================================== */
    while (1)
    {
        uint32_t now = HAL_GetTick();

        /* --- 10ms tasks: ADC, buttons, safety, charger --- */
        if ((now - tick_10ms) >= 10)
        {
            tick_10ms = now;
            ADC_UpdateFilter();
            Sensor_Update();
            Button_Scan();

            /* Safety check - will trigger emergency shutdown on critical fault */
            FaultCode_t fault = Safety_Check();
            if (fault != FAULT_NONE) {
                const ChargerStatus_t *status = Charger_GetStatus();
                if (status->state != CHARGER_STATE_FAULT &&
                    status->state != CHARGER_STATE_IDLE) {
                    Safety_EmergencyShutdown();
                }
            }

            /* Charger state machine */
            Charger_Tick();

            /* Watchdog pet */
            Safety_WatchdogRefresh();
        }

        /* --- 50ms tasks: menu processing, button event handling --- */
        if ((now - tick_50ms) >= 50)
        {
            tick_50ms = now;
            HandleButtonEvents();
            Menu_Tick();
        }

        /* --- 100ms tasks: UART telemetry --- */
        if ((now - tick_100ms) >= 100)
        {
            tick_100ms = now;
            UART_ProcessCommands();
            UART_SendTelemetry();
        }

        /* --- 1000ms tasks: LCD display update, LED update --- */
        if ((now - tick_1000ms) >= 1000)
        {
            tick_1000ms = now;
            if (Menu_IsHome()) {
                LCD_UpdateDisplay();
            }
            StatusLED_Update();
        }
    }
}

/* ============================================================================
 * PRIVATE FUNCTIONS
 * ========================================================================== */

/**
 * @brief  Update status LEDs based on charger state
 */
static void StatusLED_Update(void)
{
    const ChargerStatus_t *status = Charger_GetStatus();

    /* Green LED: Idle/Ready */
    HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN,
        (status->state == CHARGER_STATE_IDLE ||
         status->state == CHARGER_STATE_COMPLETE) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* Blue LED: Actively charging */
    HAL_GPIO_WritePin(LED_BLUE_PORT, LED_BLUE_PIN,
        (status->state == CHARGER_STATE_CHARGING ||
         status->state == CHARGER_STATE_PULSING  ||
         status->state == CHARGER_STATE_FLOAT    ||
         status->state == CHARGER_STATE_SOFTSTART) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* Red LED: Fault */
    HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN,
        (status->state == CHARGER_STATE_FAULT) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief  Handle button press events and dispatch to menu or charger
 */
static void HandleButtonEvents(void)
{
    /* START button: start charging (on home screen) or navigate up in menu */
    ButtonEvent_t evStart = Button_GetEvent(BTN_ID_START);
    /* STOP button: stop charging (on home screen) or navigate down in menu */
    ButtonEvent_t evStop  = Button_GetEvent(BTN_ID_STOP);
    /* MODE button: cycle charging mode (on home screen) or confirm in menu */
    ButtonEvent_t evMode  = Button_GetEvent(BTN_ID_MODE);
    /* MENU button: enter/exit menu */
    ButtonEvent_t evMenu  = Button_GetEvent(BTN_ID_MENU);

    if (Menu_IsHome()) {
        /* Home screen button handling */
        if (evStart == BTN_EVENT_PRESS) {
            Charger_Start();
        }
        if (evStop == BTN_EVENT_PRESS) {
            Charger_Stop();
        }
        if (evMode == BTN_EVENT_PRESS) {
            /* Cycle charging mode */
            const ChargerStatus_t *status = Charger_GetStatus();
            ChargeMode_t nextMode = (ChargeMode_t)((status->mode + 1) % CHARGE_MODE_COUNT);
            Charger_SetMode(nextMode);
        }
        if (evMenu == BTN_EVENT_PRESS) {
            Menu_SetState(MENU_STATE_MAIN);
        }
    } else {
        /* Menu is active - button events handled by Menu_Tick */
        /* Long press on MENU returns to home */
        if (evMenu == BTN_EVENT_LONG_PRESS) {
            Menu_GoHome();
        }
    }
}

/**
 * @brief  System clock configuration: 72MHz using HSE 8MHz + PLL
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Enable HSE oscillator */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL     = RCC_PLL_MUL9;  /* 8MHz * 9 = 72MHz */
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    /* Configure system clocks */
    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                       RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;  /* 36MHz (APB1 max) */
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;  /* 72MHz */
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

/**
 * @brief  Initialize GPIO for LEDs and buzzer
 */
static void GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Configure LED and buzzer output pins */
    GPIO_InitStruct.Pin   = LED_GREEN_PIN | LED_BLUE_PIN | LED_RED_PIN | BUZZER_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* All LEDs and buzzer start off */
    HAL_GPIO_WritePin(GPIOA,
        LED_GREEN_PIN | LED_BLUE_PIN | LED_RED_PIN | BUZZER_PIN,
        GPIO_PIN_RESET);
}

/**
 * @brief  Error handler - called on HAL errors
 */
void Error_Handler(void)
{
    /* Disable PWM output immediately */
    PWM_Disable();

    /* Flash red LED rapidly */
    while (1) {
        HAL_GPIO_TogglePin(LED_RED_PORT, LED_RED_PIN);
        HAL_Delay(100);
    }
}
