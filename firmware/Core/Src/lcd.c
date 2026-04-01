/**
 ******************************************************************************
 * @file    lcd.c
 * @brief   LCD 1602 driver via I2C (PCF8574 I2C backpack)
 ******************************************************************************
 *
 * PCF8574 pin mapping (standard):
 *   P0 = RS, P1 = RW (always low), P2 = EN, P3 = BL (backlight)
 *   P4 = D4, P5 = D5, P6 = D6, P7 = D7
 *
 ******************************************************************************
 */

#include "lcd.h"
#include "config.h"
#include "charger.h"
#include "safety.h"
#include "main.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* ============================================================================
 * PCF8574 BIT MASKS
 * ========================================================================== */
#define LCD_RS_BIT   (1 << 0)
#define LCD_RW_BIT   (1 << 1)
#define LCD_EN_BIT   (1 << 2)
#define LCD_BL_BIT   (1 << 3)
#define LCD_D4_BIT   (1 << 4)
#define LCD_D5_BIT   (1 << 5)
#define LCD_D6_BIT   (1 << 6)
#define LCD_D7_BIT   (1 << 7)

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static I2C_HandleTypeDef hi2c1;
static uint8_t  s_backlight   = LCD_BL_BIT;  /* Backlight on by default */
static bool     s_initialized = false;

/* Custom character patterns */
static const uint8_t s_customChars[8][8] = {
    /* LCD_CHAR_PROGRESS_FULL: Full block */
    {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F},
    /* LCD_CHAR_PROGRESS_75 */
    {0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E},
    /* LCD_CHAR_PROGRESS_50 */
    {0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C},
    /* LCD_CHAR_PROGRESS_25 */
    {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18},
    /* LCD_CHAR_DEGREE: Degree symbol */
    {0x06, 0x09, 0x09, 0x06, 0x00, 0x00, 0x00, 0x00},
    /* LCD_CHAR_ARROW_UP */
    {0x04, 0x0E, 0x1F, 0x04, 0x04, 0x04, 0x04, 0x00},
    /* LCD_CHAR_ARROW_DOWN */
    {0x04, 0x04, 0x04, 0x04, 0x1F, 0x0E, 0x04, 0x00},
    /* LCD_CHAR_BATTERY */
    {0x0E, 0x1F, 0x11, 0x11, 0x11, 0x1F, 0x1F, 0x00},
};

/* ============================================================================
 * PRIVATE FUNCTIONS
 * ========================================================================== */

static void I2C_Write(uint8_t data)
{
    data |= s_backlight;
    HAL_I2C_Master_Transmit(&hi2c1, (LCD_I2C_ADDRESS << 1), &data, 1, 10);
}

static void LCD_Pulse_Enable(uint8_t data)
{
    I2C_Write(data | LCD_EN_BIT);
    HAL_Delay(1);
    I2C_Write(data & ~LCD_EN_BIT);
    HAL_Delay(1);
}

static void LCD_Write4Bits(uint8_t nibble, uint8_t mode)
{
    uint8_t data = (nibble & 0xF0) | mode | s_backlight;
    LCD_Pulse_Enable(data);
}

static void LCD_SendByte(uint8_t byte, uint8_t mode)
{
    LCD_Write4Bits(byte & 0xF0, mode);
    LCD_Write4Bits((byte << 4) & 0xF0, mode);
}

static void LCD_Command(uint8_t cmd)
{
    LCD_SendByte(cmd, 0);  /* RS=0 for command */
}

static void LCD_WriteChar(uint8_t ch)
{
    LCD_SendByte(ch, LCD_RS_BIT);  /* RS=1 for data */
}

static void LCD_CreateCustomChar(uint8_t location, const uint8_t *pattern)
{
    LCD_Command(0x40 | ((location & 0x07) << 3));  /* CGRAM address */
    for (uint8_t i = 0; i < 8; i++) {
        LCD_WriteChar(pattern[i]);
    }
}

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

bool LCD_Init(void)
{
    /* Initialize I2C1 */
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = GPIO_PIN_6 | GPIO_PIN_7;  /* PB6=SCL, PB7=SDA */
    gpio.Mode  = GPIO_MODE_AF_OD;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio);

    hi2c1.Instance             = I2C1;
    hi2c1.Init.ClockSpeed      = 100000;    /* 100kHz */
    hi2c1.Init.DutyCycle       = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1     = 0;
    hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c1) != HAL_OK) return false;

    /* Check if LCD is present */
    if (HAL_I2C_IsDeviceReady(&hi2c1, (LCD_I2C_ADDRESS << 1), 3, 100) != HAL_OK) {
        return false;
    }

    HAL_Delay(50);

    /* HD44780 initialization sequence (4-bit mode) */
    LCD_Write4Bits(0x30, 0); HAL_Delay(5);
    LCD_Write4Bits(0x30, 0); HAL_Delay(1);
    LCD_Write4Bits(0x30, 0); HAL_Delay(1);
    LCD_Write4Bits(0x20, 0); HAL_Delay(1);  /* Set 4-bit mode */

    LCD_Command(0x28);  /* Function set: 4-bit, 2 lines, 5x8 dots */
    LCD_Command(0x08);  /* Display off */
    LCD_Command(0x01);  /* Clear display */
    HAL_Delay(2);
    LCD_Command(0x06);  /* Entry mode: increment, no shift */
    LCD_Command(0x0C);  /* Display on, cursor off, blink off */

    /* Load custom characters */
    for (uint8_t i = 0; i < 8; i++) {
        LCD_CreateCustomChar(i, s_customChars[i]);
    }
    LCD_Command(0x80);  /* Return to DDRAM address 0 */

    s_initialized = true;
    return true;
}

void LCD_Clear(void)
{
    LCD_Command(0x01);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t col, uint8_t row)
{
    uint8_t addr = (row == 0) ? col : (0x40 + col);
    LCD_Command(0x80 | addr);
}

void LCD_Print(const char *str)
{
    while (*str) {
        LCD_WriteChar((uint8_t)*str++);
    }
}

void LCD_Printf(uint8_t col, uint8_t row, const char *fmt, ...)
{
    char buf[17];  /* Max 16 chars + null */
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    LCD_SetCursor(col, row);
    LCD_Print(buf);
}

void LCD_ShowSplash(void)
{
    LCD_Clear();
    LCD_Printf(0, 0, "BatDisulfator Pro");
    LCD_Printf(0, 1, "SW PSU 12-15V/50A");
}

void LCD_ShowFault(const char *faultMsg)
{
    LCD_Clear();
    LCD_Printf(0, 0, "** FAULT **     ");
    LCD_Printf(0, 1, "%-16s", faultMsg);
}

void LCD_ShowMenuItem(const char *title, const char *value)
{
    LCD_Clear();
    LCD_Printf(0, 0, "%-16s", title);
    LCD_Printf(0, 1, "> %-14s", value);
}

void LCD_ShowChargingScreen(float voltage_V, float current_A, float temp_C,
                             uint32_t elapsed_s, uint8_t progress,
                             const char *statusMsg)
{
    /* Row 0: V=XX.XX I=XX.X T=XX */
    LCD_Printf(0, 0, "V%5.2f I%4.1fA", voltage_V, current_A);

    /* Row 1: Status + time MM:SS */
    uint32_t mm = (elapsed_s % 3600) / 60;
    uint32_t ss = elapsed_s % 60;
    LCD_Printf(0, 1, "%-8s %02lu:%02lu", statusMsg, mm, ss);

    (void)temp_C;    /* Used in full display mode */
    (void)progress;
}

void LCD_UpdateDisplay(void)
{
    const ChargerStatus_t *status = Charger_GetStatus();
    if (status == NULL) return;

    /* Row 0: Voltage + Current */
    LCD_Printf(0, 0, "V%5.2fV I%4.1fA",
               status->battVoltage_V,
               status->battCurrent_A);

    /* Row 1: Mode + State + Time */
    uint32_t hh = status->elapsedTime_s / 3600;
    uint32_t mm = (status->elapsedTime_s % 3600) / 60;

    if (status->state == CHARGER_STATE_FAULT) {
        const char *faultStr = Safety_GetFaultString((FaultCode_t)status->faultCode);
        LCD_Printf(0, 1, "%-16s", faultStr);
    } else {
        LCD_Printf(0, 1, "%-6s %02lu:%02luh %3u%%",
                   Charger_GetModeString(status->mode),
                   hh, mm,
                   status->progress_pct);
    }
}

void LCD_DrawProgressBar(uint8_t row, uint8_t startCol, uint8_t width, uint8_t pct)
{
    LCD_SetCursor(startCol, row);
    uint8_t filled = (width * pct) / 100;
    for (uint8_t i = 0; i < width; i++) {
        LCD_WriteChar((i < filled) ? LCD_CHAR_PROGRESS_FULL : ' ');
    }
}

void LCD_SetBacklight(bool on)
{
    s_backlight = on ? LCD_BL_BIT : 0;
    I2C_Write(s_backlight);  /* Update immediately */
}

/* End of lcd.c */
