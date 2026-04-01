/**
 ******************************************************************************
 * @file    button.c
 * @brief   4-button input handler with debounce, long-press, auto-repeat
 ******************************************************************************
 */

#include "button.h"
#include "config.h"
#include "main.h"

/* ============================================================================
 * PRIVATE TYPES
 * ========================================================================== */
typedef struct {
    GPIO_TypeDef   *port;
    uint16_t        pin;
    bool            active;          /* Current debounced state */
    bool            lastRaw;         /* Previous raw GPIO reading */
    uint32_t        pressedTick;     /* When button was first pressed */
    uint32_t        debounceTimer;   /* Debounce counter */
    bool            longPressSent;   /* Long press event already sent */
    uint32_t        repeatTick;      /* Auto-repeat timer */
    ButtonEvent_t   pendingEvent;    /* Pending event to be consumed */
} ButtonState_t;

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static ButtonState_t s_buttons[BTN_ID_COUNT] = {
    { BTN_START_PORT, BTN_START_PIN, false, false, 0, 0, false, 0, BTN_EVENT_NONE },
    { BTN_STOP_PORT,  BTN_STOP_PIN,  false, false, 0, 0, false, 0, BTN_EVENT_NONE },
    { BTN_MODE_PORT,  BTN_MODE_PIN,  false, false, 0, 0, false, 0, BTN_EVENT_NONE },
    { BTN_MENU_PORT,  BTN_MENU_PIN,  false, false, 0, 0, false, 0, BTN_EVENT_NONE },
};

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void Button_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* All buttons: input with internal pull-up (buttons connect to GND) */
    gpio.Pin  = BTN_START_PIN | BTN_STOP_PIN | BTN_MODE_PIN | BTN_MENU_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &gpio);
}

void Button_Scan(void)
{
    uint32_t now = HAL_GetTick();

    for (uint8_t i = 0; i < BTN_ID_COUNT; i++) {
        ButtonState_t *btn = &s_buttons[i];

        /* Read raw state: LOW = pressed (active-low with pull-up) */
        bool rawPressed = (HAL_GPIO_ReadPin(btn->port, btn->pin) == GPIO_PIN_RESET);

        /* Debounce: state must be stable for BTN_DEBOUNCE_MS */
        if (rawPressed != btn->lastRaw) {
            btn->debounceTimer = now;
            btn->lastRaw = rawPressed;
        }

        if ((now - btn->debounceTimer) >= BTN_DEBOUNCE_MS) {
            if (rawPressed != btn->active) {
                btn->active = rawPressed;

                if (rawPressed) {
                    /* Button just pressed */
                    btn->pressedTick   = now;
                    btn->longPressSent = false;
                    btn->repeatTick    = now;
                } else {
                    /* Button released */
                    if (!btn->longPressSent) {
                        /* Short press event */
                        btn->pendingEvent = BTN_EVENT_PRESS;
                    }
                    btn->longPressSent = false;
                }
            }

            /* Long press detection */
            if (btn->active && !btn->longPressSent) {
                if ((now - btn->pressedTick) >= BTN_LONG_PRESS_MS) {
                    btn->pendingEvent  = BTN_EVENT_LONG_PRESS;
                    btn->longPressSent = true;
                    btn->repeatTick    = now;
                }
            }

            /* Auto-repeat while held after long press */
            if (btn->active && btn->longPressSent) {
                if ((now - btn->repeatTick) >= BTN_REPEAT_RATE_MS) {
                    btn->repeatTick   = now;
                    btn->pendingEvent = BTN_EVENT_REPEAT;
                }
            }
        }
    }
}

ButtonEvent_t Button_GetEvent(ButtonId_t id)
{
    if (id >= BTN_ID_COUNT) return BTN_EVENT_NONE;
    ButtonEvent_t evt = s_buttons[id].pendingEvent;
    s_buttons[id].pendingEvent = BTN_EVENT_NONE;
    return evt;
}

bool Button_IsHeld(ButtonId_t id)
{
    if (id >= BTN_ID_COUNT) return false;
    return s_buttons[id].active;
}

void Button_ClearAllEvents(void)
{
    for (uint8_t i = 0; i < BTN_ID_COUNT; i++) {
        s_buttons[i].pendingEvent = BTN_EVENT_NONE;
    }
}
