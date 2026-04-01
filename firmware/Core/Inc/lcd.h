/**
 ******************************************************************************
 * @file    lcd.h
 * @brief   LCD 1602 driver via I2C (PCF8574 backpack) interface
 ******************************************************************************
 */

#ifndef LCD_H
#define LCD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * LCD CUSTOM CHARACTERS (PROGMEM indices 0-7)
 * ========================================================================== */
#define LCD_CHAR_PROGRESS_FULL  0    /* Full block ████ */
#define LCD_CHAR_PROGRESS_75    1    /* 3/4 block ███░ */
#define LCD_CHAR_PROGRESS_50    2    /* 1/2 block ██░░ */
#define LCD_CHAR_PROGRESS_25    3    /* 1/4 block █░░░ */
#define LCD_CHAR_DEGREE         4    /* Degree symbol ° */
#define LCD_CHAR_ARROW_UP       5    /* Up arrow ↑ */
#define LCD_CHAR_ARROW_DOWN     6    /* Down arrow ↓ */
#define LCD_CHAR_BATTERY        7    /* Battery icon */

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize LCD over I2C
 * @retval true if LCD found and initialized successfully
 */
bool LCD_Init(void);

/**
 * @brief  Clear LCD display
 */
void LCD_Clear(void);

/**
 * @brief  Move cursor to position
 * @param  col  Column (0-15)
 * @param  row  Row (0-1)
 */
void LCD_SetCursor(uint8_t col, uint8_t row);

/**
 * @brief  Print string at current cursor position
 * @param  str  Null-terminated string (max 16 chars per row)
 */
void LCD_Print(const char *str);

/**
 * @brief  Print formatted string (uses snprintf internally)
 * @param  col   Column position
 * @param  row   Row position
 * @param  fmt   Format string
 * @param  ...   Variable arguments
 */
void LCD_Printf(uint8_t col, uint8_t row, const char *fmt, ...);

/**
 * @brief  Update main monitoring display
 *         Row 0: Voltage + Current + Temperature
 *         Row 1: Status + Mode + Time/Progress
 */
void LCD_UpdateDisplay(void);

/**
 * @brief  Show charging status screen
 * @param  voltage_V   Battery voltage
 * @param  current_A   Charging current
 * @param  temp_C      Temperature
 * @param  elapsed_s   Elapsed time in seconds
 * @param  progress    Progress percentage (0-100)
 * @param  statusMsg   Status message string (max 12 chars)
 */
void LCD_ShowChargingScreen(float voltage_V, float current_A, float temp_C,
                             uint32_t elapsed_s, uint8_t progress,
                             const char *statusMsg);

/**
 * @brief  Show menu item on LCD
 * @param  title   Menu item title
 * @param  value   Value string
 */
void LCD_ShowMenuItem(const char *title, const char *value);

/**
 * @brief  Show splash screen on startup
 */
void LCD_ShowSplash(void);

/**
 * @brief  Show fault screen with error code
 * @param  faultMsg  Fault message string
 */
void LCD_ShowFault(const char *faultMsg);

/**
 * @brief  Control LCD backlight
 * @param  on  true = backlight on, false = off
 */
void LCD_SetBacklight(bool on);

/**
 * @brief  Draw progress bar on specified row
 * @param  row      Row (0-1)
 * @param  startCol Start column
 * @param  width    Bar width in characters (max 16)
 * @param  pct      Fill percentage (0-100)
 */
void LCD_DrawProgressBar(uint8_t row, uint8_t startCol, uint8_t width, uint8_t pct);

#ifdef __cplusplus
}
#endif

#endif /* LCD_H */
