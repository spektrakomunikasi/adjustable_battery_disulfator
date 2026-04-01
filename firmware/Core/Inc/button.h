/**
 ******************************************************************************
 * @file    button.h
 * @brief   4-button input handler interface
 *          Buttons: START, STOP, MODE, MENU
 ******************************************************************************
 */

#ifndef BUTTON_H
#define BUTTON_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * BUTTON DEFINITIONS
 * ========================================================================== */
typedef enum {
    BTN_ID_START  = 0,
    BTN_ID_STOP   = 1,
    BTN_ID_MODE   = 2,
    BTN_ID_MENU   = 3,
    BTN_ID_COUNT  = 4
} ButtonId_t;

/* Button event types */
typedef enum {
    BTN_EVENT_NONE        = 0,
    BTN_EVENT_PRESS       = 1,   /* Single press */
    BTN_EVENT_LONG_PRESS  = 2,   /* Long press (>1000ms) */
    BTN_EVENT_REPEAT      = 3    /* Auto-repeat while held */
} ButtonEvent_t;

/* Button debounce timing */
#define BTN_DEBOUNCE_MS     20    /* Debounce time */
#define BTN_LONG_PRESS_MS   1000  /* Long press threshold */
#define BTN_REPEAT_RATE_MS  200   /* Auto-repeat rate */

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize button GPIO and interrupt
 */
void Button_Init(void);

/**
 * @brief  Scan button states - call every 10ms in main loop or timer ISR
 */
void Button_Scan(void);

/**
 * @brief  Get pending button event (clears event after reading)
 * @param  id     Button ID to check
 * @retval Button event type, or BTN_EVENT_NONE
 */
ButtonEvent_t Button_GetEvent(ButtonId_t id);

/**
 * @brief  Check if button is currently held
 * @param  id  Button ID
 * @retval true if button is physically pressed
 */
bool Button_IsHeld(ButtonId_t id);

/**
 * @brief  Clear all pending button events
 */
void Button_ClearAllEvents(void);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_H */
