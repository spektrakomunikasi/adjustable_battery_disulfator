/**
 ******************************************************************************
 * @file    uart.h
 * @brief   UART debug interface for telemetry and diagnostics
 ******************************************************************************
 */

#ifndef UART_H
#define UART_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize UART1 at 115200 baud
 */
void UART_Init(void);

/**
 * @brief  Transmit telemetry packet (call every UART_TELEMETRY_INTERVAL_MS)
 *         Format: CSV with timestamp, voltage, current, temp, mode, state, pwm
 */
void UART_SendTelemetry(void);

/**
 * @brief  Print string to UART
 * @param  str  Null-terminated string
 */
void UART_Print(const char *str);

/**
 * @brief  Print formatted string to UART
 * @param  fmt  Format string
 */
void UART_Printf(const char *fmt, ...);

/**
 * @brief  Process incoming UART command (if any)
 *         Supported commands: RESET, STATUS, PARAMS, CAL_V, CAL_I, DEFAULTS
 */
void UART_ProcessCommands(void);

/**
 * @brief  Print startup banner with firmware version
 */
void UART_PrintBanner(void);

#ifdef __cplusplus
}
#endif

#endif /* UART_H */
