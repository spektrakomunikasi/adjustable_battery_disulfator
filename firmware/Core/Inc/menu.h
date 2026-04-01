/**
 ******************************************************************************
 * @file    menu.h
 * @brief   User interface menu system interface
 *          4-button navigation: START(UP), STOP(DOWN), MODE(SELECT), MENU(BACK)
 ******************************************************************************
 */

#ifndef MENU_H
#define MENU_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * MENU STATES
 * ========================================================================== */
typedef enum {
    MENU_STATE_HOME          = 0,   /* Main monitoring screen */
    MENU_STATE_MAIN          = 1,   /* Main menu */
    MENU_STATE_PARAM_CURRENT = 2,   /* Adjust charging current */
    MENU_STATE_PARAM_TARGET  = 3,   /* Adjust target voltage */
    MENU_STATE_PARAM_FLOAT   = 4,   /* Adjust float voltage */
    MENU_STATE_PARAM_PULSE_F = 5,   /* Adjust pulse frequency */
    MENU_STATE_PARAM_PULSE_I = 6,   /* Adjust pulse interval */
    MENU_STATE_PARAM_PULSE_W = 7,   /* Adjust pulse width */
    MENU_STATE_PARAM_TEMP    = 8,   /* Adjust temperature threshold */
    MENU_STATE_PARAM_TIMEOUT = 9,   /* Adjust charging timeout */
    MENU_STATE_PARAM_SOFTS   = 10,  /* Adjust soft-start time */
    MENU_STATE_BATT_CAP      = 11,  /* Select battery capacity */
    MENU_STATE_MODE_SELECT   = 12,  /* Select charging mode */
    MENU_STATE_PROFILES      = 13,  /* Save/load profiles */
    MENU_STATE_CALIBRATION   = 14,  /* Calibration submenu */
    MENU_STATE_RESET         = 15,  /* Factory reset confirmation */
    MENU_STATE_COUNT         = 16
} MenuState_t;

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize menu system
 */
void Menu_Init(void);

/**
 * @brief  Process menu logic - call every 50ms
 */
void Menu_Tick(void);

/**
 * @brief  Get current menu state
 */
MenuState_t Menu_GetState(void);

/**
 * @brief  Force menu to specific state
 */
void Menu_SetState(MenuState_t state);

/**
 * @brief  Return to home monitoring screen
 */
void Menu_GoHome(void);

/**
 * @brief  Check if menu is in home/monitoring screen
 * @retval true if on home screen (normal display update allowed)
 */
bool Menu_IsHome(void);

#ifdef __cplusplus
}
#endif

#endif /* MENU_H */
