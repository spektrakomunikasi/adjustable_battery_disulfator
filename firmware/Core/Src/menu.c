/**
 ******************************************************************************
 * @file    menu.c
 * @brief   User interface menu system
 *
 * Button mapping in menu:
 *   START (UP)   - Navigate up / increase value
 *   STOP  (DOWN) - Navigate down / decrease value
 *   MODE  (SEL)  - Select / confirm / enter submenu
 *   MENU  (BACK) - Back / exit menu (long press = go home)
 *
 ******************************************************************************
 */

#include "menu.h"
#include "config.h"
#include "button.h"
#include "lcd.h"
#include "charger.h"
#include "eeprom.h"
#include "uart.h"
#include <stdio.h>
#include <string.h>

/* ============================================================================
 * MENU ITEM DEFINITIONS
 * ========================================================================== */
typedef struct {
    const char  *title;           /* Display title (max 16 chars) */
    MenuState_t  state;           /* This item's state */
} MenuItem_t;

static const MenuItem_t s_mainMenu[] = {
    { "Charge Current",  MENU_STATE_PARAM_CURRENT },
    { "Target Voltage",  MENU_STATE_PARAM_TARGET  },
    { "Float Voltage",   MENU_STATE_PARAM_FLOAT   },
    { "Pulse Freq kHz",  MENU_STATE_PARAM_PULSE_F },
    { "Pulse Interval",  MENU_STATE_PARAM_PULSE_I },
    { "Pulse Width %",   MENU_STATE_PARAM_PULSE_W },
    { "Temp Threshold",  MENU_STATE_PARAM_TEMP    },
    { "Timeout (hr)",    MENU_STATE_PARAM_TIMEOUT },
    { "Soft-Start (s)",  MENU_STATE_PARAM_SOFTS   },
    { "Battery Cap.",    MENU_STATE_BATT_CAP      },
    { "Charge Mode",     MENU_STATE_MODE_SELECT   },
    { "Save Profile",    MENU_STATE_PROFILES      },
    { "Calibration",     MENU_STATE_CALIBRATION   },
    { "Factory Reset",   MENU_STATE_RESET         },
    { "< Back",          MENU_STATE_HOME          },
};
#define MAIN_MENU_COUNT  (sizeof(s_mainMenu) / sizeof(s_mainMenu[0]))

/* Battery capacity options */
static const uint16_t s_battCapOptions[] = { 7, 10, 20, 40, 60, 100 };
#define BATT_CAP_COUNT   (sizeof(s_battCapOptions) / sizeof(s_battCapOptions[0]))

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static MenuState_t  s_menuState    = MENU_STATE_HOME;
static uint8_t      s_menuIndex    = 0;       /* Current selection in main menu */
static uint8_t      s_battCapIndex = 4;       /* Index into s_battCapOptions (default 60Ah) */
static bool         s_dirty        = false;   /* Parameters changed, need saving */

/* ============================================================================
 * PRIVATE FUNCTION PROTOTYPES
 * ========================================================================== */
static void Menu_DrawMain(void);
static void Menu_DrawParamEdit(const char *title, const char *value);
static void Menu_HandleMain(void);
static void Menu_HandleParamCurrent(void);
static void Menu_HandleParamTarget(void);
static void Menu_HandleParamFloat(void);
static void Menu_HandleParamPulseF(void);
static void Menu_HandleParamPulseI(void);
static void Menu_HandleParamPulseW(void);
static void Menu_HandleParamTemp(void);
static void Menu_HandleParamTimeout(void);
static void Menu_HandleParamSoftStart(void);
static void Menu_HandleBattCap(void);
static void Menu_HandleMode(void);
static void Menu_HandleProfiles(void);
static void Menu_HandleCalibration(void);
static void Menu_HandleReset(void);
static void Menu_SaveIfDirty(void);

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void Menu_Init(void)
{
    s_menuState = MENU_STATE_HOME;
    s_menuIndex = 0;
    s_dirty     = false;

    /* Find battery capacity index matching current params */
    ChargerParams_t *params = Charger_GetParams();
    for (uint8_t i = 0; i < BATT_CAP_COUNT; i++) {
        if (s_battCapOptions[i] == params->battCapacity_Ah) {
            s_battCapIndex = i;
            break;
        }
    }
}

void Menu_Tick(void)
{
    switch (s_menuState) {
        case MENU_STATE_HOME:
            /* Nothing - home screen handled by main loop */
            break;
        case MENU_STATE_MAIN:
            Menu_HandleMain();
            break;
        case MENU_STATE_PARAM_CURRENT:
            Menu_HandleParamCurrent();
            break;
        case MENU_STATE_PARAM_TARGET:
            Menu_HandleParamTarget();
            break;
        case MENU_STATE_PARAM_FLOAT:
            Menu_HandleParamFloat();
            break;
        case MENU_STATE_PARAM_PULSE_F:
            Menu_HandleParamPulseF();
            break;
        case MENU_STATE_PARAM_PULSE_I:
            Menu_HandleParamPulseI();
            break;
        case MENU_STATE_PARAM_PULSE_W:
            Menu_HandleParamPulseW();
            break;
        case MENU_STATE_PARAM_TEMP:
            Menu_HandleParamTemp();
            break;
        case MENU_STATE_PARAM_TIMEOUT:
            Menu_HandleParamTimeout();
            break;
        case MENU_STATE_PARAM_SOFTS:
            Menu_HandleParamSoftStart();
            break;
        case MENU_STATE_BATT_CAP:
            Menu_HandleBattCap();
            break;
        case MENU_STATE_MODE_SELECT:
            Menu_HandleMode();
            break;
        case MENU_STATE_PROFILES:
            Menu_HandleProfiles();
            break;
        case MENU_STATE_CALIBRATION:
            Menu_HandleCalibration();
            break;
        case MENU_STATE_RESET:
            Menu_HandleReset();
            break;
        default:
            s_menuState = MENU_STATE_HOME;
            break;
    }
}

MenuState_t Menu_GetState(void)  { return s_menuState; }
void Menu_SetState(MenuState_t state)
{
    s_menuState = state;
    s_menuIndex = 0;
    LCD_Clear();
    if (state == MENU_STATE_MAIN) {
        Menu_DrawMain();
    }
}

void Menu_GoHome(void)
{
    Menu_SaveIfDirty();
    s_menuState = MENU_STATE_HOME;
    LCD_Clear();
}

bool Menu_IsHome(void) { return (s_menuState == MENU_STATE_HOME); }

/* ============================================================================
 * PRIVATE FUNCTIONS
 * ========================================================================== */

static void Menu_DrawMain(void)
{
    LCD_Printf(0, 0, "%-16s", s_mainMenu[s_menuIndex].title);
    /* Show index indicator */
    uint8_t next = (s_menuIndex + 1) % MAIN_MENU_COUNT;
    LCD_Printf(0, 1, "> %-14s", s_mainMenu[next].title);
}

static void Menu_DrawParamEdit(const char *title, const char *value)
{
    LCD_Printf(0, 0, "%-16s", title);
    LCD_Printf(0, 1, "< %-12s >", value);
}

static void Menu_HandleMain(void)
{
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evSel  = Button_GetEvent(BTN_ID_MODE);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);

    bool changed = false;

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        s_menuIndex = (s_menuIndex + MAIN_MENU_COUNT - 1) % MAIN_MENU_COUNT;
        changed = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        s_menuIndex = (s_menuIndex + 1) % MAIN_MENU_COUNT;
        changed = true;
    }
    if (evSel == BTN_EVENT_PRESS) {
        MenuState_t dest = s_mainMenu[s_menuIndex].state;
        Menu_SetState(dest);
        return;
    }
    if (evBack == BTN_EVENT_PRESS || evBack == BTN_EVENT_LONG_PRESS) {
        Menu_GoHome();
        return;
    }

    if (changed) Menu_DrawMain();
}

static void Menu_HandleParamCurrent(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->chargeCurrent_A < CHARGE_CURRENT_MAX_A)
            p->chargeCurrent_A += CHARGE_CURRENT_STEP_A;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->chargeCurrent_A > CHARGE_CURRENT_MIN_A)
            p->chargeCurrent_A -= CHARGE_CURRENT_STEP_A;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%2uA", p->chargeCurrent_A);
    Menu_DrawParamEdit("Charge Current", val);
}

static void Menu_HandleParamTarget(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->targetVoltage_V < TARGET_VOLTAGE_MAX_V - 0.05f)
            p->targetVoltage_V += TARGET_VOLTAGE_STEP_V;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->targetVoltage_V > TARGET_VOLTAGE_MIN_V + 0.05f)
            p->targetVoltage_V -= TARGET_VOLTAGE_STEP_V;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%.1fV", (double)p->targetVoltage_V);
    Menu_DrawParamEdit("Target Voltage", val);
}

static void Menu_HandleParamFloat(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->floatVoltage_V < FLOAT_VOLTAGE_MAX_V - 0.05f)
            p->floatVoltage_V += FLOAT_VOLTAGE_STEP_V;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->floatVoltage_V > FLOAT_VOLTAGE_MIN_V + 0.05f)
            p->floatVoltage_V -= FLOAT_VOLTAGE_STEP_V;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%.1fV", (double)p->floatVoltage_V);
    Menu_DrawParamEdit("Float Voltage", val);
}

static void Menu_HandleParamPulseF(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->pulseFreq_kHz < PULSE_FREQ_MAX_KHZ)
            p->pulseFreq_kHz += PULSE_FREQ_STEP_KHZ;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->pulseFreq_kHz > PULSE_FREQ_MIN_KHZ)
            p->pulseFreq_kHz -= PULSE_FREQ_STEP_KHZ;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%ukHz", p->pulseFreq_kHz);
    Menu_DrawParamEdit("Pulse Freq", val);
}

static void Menu_HandleParamPulseI(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->pulseInterval_s < PULSE_INTERVAL_MAX_S)
            p->pulseInterval_s += PULSE_INTERVAL_STEP_S;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->pulseInterval_s > PULSE_INTERVAL_MIN_S)
            p->pulseInterval_s -= PULSE_INTERVAL_STEP_S;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%us", p->pulseInterval_s);
    Menu_DrawParamEdit("Pulse Interval", val);
}

static void Menu_HandleParamPulseW(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->pulseWidth_pct < PULSE_WIDTH_MAX_PCT)
            p->pulseWidth_pct += PULSE_WIDTH_STEP_PCT;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->pulseWidth_pct > PULSE_WIDTH_MIN_PCT)
            p->pulseWidth_pct -= PULSE_WIDTH_STEP_PCT;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%u%%", p->pulseWidth_pct);
    Menu_DrawParamEdit("Pulse Width", val);
}

static void Menu_HandleParamTemp(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->tempThreshold_C < TEMP_THRESHOLD_MAX_C)
            p->tempThreshold_C += TEMP_THRESHOLD_STEP_C;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->tempThreshold_C > TEMP_THRESHOLD_MIN_C)
            p->tempThreshold_C -= TEMP_THRESHOLD_STEP_C;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%u\xDF""C", p->tempThreshold_C);
    Menu_DrawParamEdit("Temp Threshold", val);
}

static void Menu_HandleParamTimeout(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->timeout_hr < CHARGE_TIMEOUT_MAX_HR)
            p->timeout_hr += CHARGE_TIMEOUT_STEP_HR;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->timeout_hr > CHARGE_TIMEOUT_MIN_HR)
            p->timeout_hr -= CHARGE_TIMEOUT_STEP_HR;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%uhr", p->timeout_hr);
    Menu_DrawParamEdit("Timeout", val);
}

static void Menu_HandleParamSoftStart(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (p->softStartTime_s < SOFTSTART_TIME_MAX_S)
            p->softStartTime_s += SOFTSTART_TIME_STEP_S;
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (p->softStartTime_s > SOFTSTART_TIME_MIN_S)
            p->softStartTime_s -= SOFTSTART_TIME_STEP_S;
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%us", p->softStartTime_s);
    Menu_DrawParamEdit("Soft-Start", val);
}

static void Menu_HandleBattCap(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[8];

    if (evUp == BTN_EVENT_PRESS || evUp == BTN_EVENT_REPEAT) {
        if (s_battCapIndex > 0) s_battCapIndex--;
        p->battCapacity_Ah = s_battCapOptions[s_battCapIndex];
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS || evDown == BTN_EVENT_REPEAT) {
        if (s_battCapIndex < BATT_CAP_COUNT - 1) s_battCapIndex++;
        p->battCapacity_Ah = s_battCapOptions[s_battCapIndex];
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "%uAh", p->battCapacity_Ah);
    Menu_DrawParamEdit("Battery Cap.", val);
}

static void Menu_HandleMode(void)
{
    ChargerParams_t *p = Charger_GetParams();
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);

    static const char *modeNames[CHARGE_MODE_COUNT] = {
        "CC Normal", "Disulfation", "Float Eq."
    };

    if (evUp == BTN_EVENT_PRESS) {
        p->mode = (ChargeMode_t)((p->mode + CHARGE_MODE_COUNT - 1) % CHARGE_MODE_COUNT);
        Charger_SetMode(p->mode);
        s_dirty = true;
    }
    if (evDown == BTN_EVENT_PRESS) {
        p->mode = (ChargeMode_t)((p->mode + 1) % CHARGE_MODE_COUNT);
        Charger_SetMode(p->mode);
        s_dirty = true;
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    Menu_DrawParamEdit("Charge Mode", modeNames[p->mode]);
}

static void Menu_HandleProfiles(void)
{
    static uint8_t profileIdx = 0;
    ButtonEvent_t evUp   = Button_GetEvent(BTN_ID_START);
    ButtonEvent_t evDown = Button_GetEvent(BTN_ID_STOP);
    ButtonEvent_t evSel  = Button_GetEvent(BTN_ID_MODE);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    char val[16];

    if (evUp == BTN_EVENT_PRESS) {
        profileIdx = (profileIdx > 0) ? profileIdx - 1 : EEPROM_MAX_PROFILES - 1;
    }
    if (evDown == BTN_EVENT_PRESS) {
        profileIdx = (profileIdx + 1) % EEPROM_MAX_PROFILES;
    }
    if (evSel == BTN_EVENT_PRESS) {
        /* Save current params to profile */
        EEPROM_SaveProfile(profileIdx, Charger_GetParams());
        LCD_Printf(0, 1, "Saved Slot %u!   ", profileIdx + 1);
        HAL_Delay(1000);
    }
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    snprintf(val, sizeof(val), "Slot %u (SAVE)", profileIdx + 1);
    Menu_DrawParamEdit("Profile Save", val);
}

static void Menu_HandleCalibration(void)
{
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);
    if (evBack == BTN_EVENT_PRESS) {
        Menu_SetState(MENU_STATE_MAIN);
        return;
    }
    /* Placeholder - full calibration procedure in UART interface */
    LCD_Printf(0, 0, "Use UART to cal ");
    LCD_Printf(0, 1, "See docs/CAL.md ");
}

static void Menu_HandleReset(void)
{
    static bool confirmed = false;
    ButtonEvent_t evSel  = Button_GetEvent(BTN_ID_MODE);
    ButtonEvent_t evBack = Button_GetEvent(BTN_ID_MENU);

    if (!confirmed) {
        LCD_Printf(0, 0, "Factory Reset?  ");
        LCD_Printf(0, 1, "MODE=YES MENU=NO");
        if (evSel == BTN_EVENT_PRESS) {
            confirmed = true;
            EEPROM_FactoryReset();
            Charger_LoadDefaults();
            s_dirty = false;
            LCD_Printf(0, 0, "Reset Complete! ");
            LCD_Printf(0, 1, "Defaults loaded ");
            HAL_Delay(2000);
            confirmed = false;
            Menu_GoHome();
        }
    }
    if (evBack == BTN_EVENT_PRESS) {
        confirmed = false;
        Menu_SetState(MENU_STATE_MAIN);
    }
}

static void Menu_SaveIfDirty(void)
{
    if (!s_dirty) return;

    StoredConfig_t cfg = {0};
    if (!EEPROM_LoadConfig(&cfg)) {
        /* Initialize with defaults if no existing config */
        cfg.voltCalFactor  = 1.0f;
        cfg.currCalFactor  = 1.0f;
        cfg.currZeroOffset = ACS712_ZERO_OFFSET_V;
    }

    ChargerParams_t *params = Charger_GetParams();
    cfg.params = *params;
    cfg.magic   = EEPROM_MAGIC_WORD;
    cfg.version = EEPROM_VERSION;
    cfg.crc     = EEPROM_CalculateCRC((const uint8_t*)&cfg,
                                       sizeof(cfg) - sizeof(cfg.crc));

    EEPROM_SaveConfig(&cfg);
    s_dirty = false;
    UART_Print("Parameters saved to flash\r\n");
}
