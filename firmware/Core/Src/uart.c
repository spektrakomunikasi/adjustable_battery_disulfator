/**
 ******************************************************************************
 * @file    uart.c
 * @brief   UART1 debug interface at 115200 baud
 *          Telemetry streaming and diagnostic commands
 ******************************************************************************
 */

#include "uart.h"
#include "config.h"
#include "charger.h"
#include "sensor.h"
#include "safety.h"
#include "eeprom.h"
#include "main.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static UART_HandleTypeDef huart1;
static char     s_txBuf[256];
static uint8_t  s_rxBuf[64];
static uint8_t  s_rxByte;
static uint8_t  s_rxIndex = 0;
static bool     s_cmdReady = false;

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void UART_Init(void)
{
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* PA9 = TX, PA10 = RX */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = GPIO_PIN_9;
    gpio.Mode  = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);

    gpio.Pin  = GPIO_PIN_10;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);

    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = UART_BAUDRATE;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart1);

    /* Enable UART RX interrupt for command reception */
    HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);
}

void UART_Print(const char *str)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)str, (uint16_t)strlen(str), 100);
}

void UART_Printf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(s_txBuf, sizeof(s_txBuf), fmt, args);
    va_end(args);
    UART_Print(s_txBuf);
}

void UART_PrintBanner(void)
{
    UART_Print("\r\n");
    UART_Print("========================================\r\n");
    UART_Print("  BatDisulfator Pro v" FIRMWARE_VERSION "\r\n");
    UART_Print("  STM32F103C8T6 @ 72MHz\r\n");
    UART_Print("  PSU: Switching 12-15V / 50A\r\n");
    UART_Print("  Battery: 12V Lead-Acid 7-100Ah\r\n");
    UART_Print("  Date: " FIRMWARE_DATE "\r\n");
    UART_Print("========================================\r\n");
    UART_Print("Commands: STATUS, PARAMS, START, STOP,\r\n");
    UART_Print("  CAL_V <factor>, CAL_I <factor>,\r\n");
    UART_Print("  DEFAULTS, RESET\r\n");
    UART_Print("========================================\r\n\r\n");
}

void UART_SendTelemetry(void)
{
    const ChargerStatus_t *status = Charger_GetStatus();
    const ChargerParams_t *params = Charger_GetParams();

    /* CSV format: timestamp, V, I, T, Vpsu, mode, state, pwm%, Ah, progress */
    UART_Printf("TEL,%lu,%.2f,%.1f,%.1f,%.2f,%s,%s,%u,%.2f,%u\r\n",
        HAL_GetTick(),
        (double)status->battVoltage_V,
        (double)status->battCurrent_A,
        (double)status->battTemp_C,
        (double)status->psuVoltage_V,
        Charger_GetModeString(status->mode),
        Charger_GetStateString(status->state),
        status->pwmDuty_pct,
        (double)status->chargedAh,
        status->progress_pct);

    /* Alert if fault active */
    if (status->faultCode != FAULT_NONE) {
        UART_Printf("FAULT: %s (code=0x%04X)\r\n",
            Safety_GetFaultString((FaultCode_t)status->faultCode),
            (unsigned)status->faultCode);
    }

    (void)params;
}

void UART_ProcessCommands(void)
{
    if (!s_cmdReady) return;
    s_cmdReady = false;

    char *cmd = (char*)s_rxBuf;

    if (strncmp(cmd, "STATUS", 6) == 0) {
        const ChargerStatus_t *s = Charger_GetStatus();
        UART_Printf("=== STATUS ===\r\n");
        UART_Printf("State:   %s\r\n", Charger_GetStateString(s->state));
        UART_Printf("Mode:    %s\r\n", Charger_GetModeString(s->mode));
        UART_Printf("Vbat:    %.2fV\r\n", (double)s->battVoltage_V);
        UART_Printf("Ibat:    %.1fA\r\n",  (double)s->battCurrent_A);
        UART_Printf("Temp:    %.1fC\r\n",  (double)s->battTemp_C);
        UART_Printf("Vpsu:    %.2fV\r\n",  (double)s->psuVoltage_V);
        UART_Printf("Elapsed: %lus\r\n",   s->elapsedTime_s);
        UART_Printf("Charged: %.2fAh\r\n", (double)s->chargedAh);
        UART_Printf("PWM:     %u%%\r\n",   s->pwmDuty_pct);
        UART_Printf("Fault:   0x%04X\r\n", (unsigned)s->faultCode);

    } else if (strncmp(cmd, "PARAMS", 6) == 0) {
        const ChargerParams_t *p = Charger_GetParams();
        UART_Printf("=== PARAMS ===\r\n");
        UART_Printf("BattCap:   %uAh\r\n",  p->battCapacity_Ah);
        UART_Printf("Current:   %uA\r\n",   p->chargeCurrent_A);
        UART_Printf("TargetV:   %.1fV\r\n", (double)p->targetVoltage_V);
        UART_Printf("FloatV:    %.1fV\r\n", (double)p->floatVoltage_V);
        UART_Printf("PulseFreq: %ukHz\r\n", p->pulseFreq_kHz);
        UART_Printf("PulseInt:  %us\r\n",   p->pulseInterval_s);
        UART_Printf("PulseW:    %u%%\r\n",  p->pulseWidth_pct);
        UART_Printf("TempThr:   %uC\r\n",   p->tempThreshold_C);
        UART_Printf("Timeout:   %uhr\r\n",  p->timeout_hr);
        UART_Printf("SoftStart: %us\r\n",   p->softStartTime_s);
        UART_Printf("Mode:      %s\r\n",    Charger_GetModeString(p->mode));

    } else if (strncmp(cmd, "START", 5) == 0) {
        if (Charger_Start()) {
            UART_Print("Charger started via UART\r\n");
        } else {
            UART_Print("Cannot start: invalid state\r\n");
        }

    } else if (strncmp(cmd, "STOP", 4) == 0) {
        Charger_Stop();
        UART_Print("Charger stopped via UART\r\n");

    } else if (strncmp(cmd, "DEFAULTS", 8) == 0) {
        Charger_LoadDefaults();
        UART_Print("Factory defaults loaded\r\n");

    } else if (strncmp(cmd, "RESET", 5) == 0) {
        EEPROM_FactoryReset();
        Charger_LoadDefaults();
        UART_Print("Full reset done. Rebooting...\r\n");
        HAL_Delay(100);
        NVIC_SystemReset();

    } else if (strncmp(cmd, "CAL_V", 5) == 0) {
        float factor = 0.0f;
        if (sscanf(cmd + 5, " %f", &factor) == 1 && factor > 0.5f && factor < 2.0f) {
            Sensor_SetVoltageCalFactor(factor);
            UART_Printf("Voltage cal factor set to %.4f\r\n", (double)factor);
        } else {
            UART_Print("Usage: CAL_V <factor>  (e.g., CAL_V 1.023)\r\n");
        }

    } else if (strncmp(cmd, "CAL_I", 5) == 0) {
        float factor = 0.0f;
        if (sscanf(cmd + 5, " %f", &factor) == 1 && factor > 0.5f && factor < 2.0f) {
            Sensor_SetCurrentCalFactor(factor);
            UART_Printf("Current cal factor set to %.4f\r\n", (double)factor);
        } else {
            UART_Print("Usage: CAL_I <factor>  (e.g., CAL_I 0.985)\r\n");
        }

    } else if (strlen(cmd) > 0) {
        UART_Printf("Unknown command: '%s'\r\n", cmd);
        UART_Print("Commands: STATUS, PARAMS, START, STOP, DEFAULTS, RESET, CAL_V, CAL_I\r\n");
    }

    memset(s_rxBuf, 0, sizeof(s_rxBuf));
    s_rxIndex = 0;
}

/* ============================================================================
 * UART RX INTERRUPT CALLBACK
 * ========================================================================== */

/**
 * @brief  Called from HAL UART RX complete interrupt
 *         Accumulates received characters until CR/LF
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        if (s_rxByte == '\r' || s_rxByte == '\n') {
            s_rxBuf[s_rxIndex] = '\0';
            if (s_rxIndex > 0) {
                s_cmdReady = true;
            }
            s_rxIndex = 0;
        } else if (s_rxIndex < sizeof(s_rxBuf) - 1) {
            s_rxBuf[s_rxIndex++] = s_rxByte;
        }
        /* Re-enable receive interrupt */
        HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);
    }
}
