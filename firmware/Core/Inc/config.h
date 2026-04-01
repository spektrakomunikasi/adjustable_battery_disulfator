/**
 ******************************************************************************
 * @file    config.h
 * @brief   Tunable constants for Adjustable Battery Disulfator
 *          STM32F103C8T6 - Switching PSU Version (12-15V / 50A)
 ******************************************************************************
 * @note    Power Supply: Switching PSU 12V-15V / 50A (e.g., Mean Well RSP-500-15)
 *          - Direct DC input, no rectifier required
 *          - Supports charging 7Ah to 100Ah lead-acid batteries
 *          - Max charging current: 30A (hardware limited, PSU can do 50A)
 ******************************************************************************
 */

#ifndef CONFIG_H
#define CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * SYSTEM CONFIGURATION
 * ========================================================================== */
#define FIRMWARE_VERSION            "2.0.0"
#define FIRMWARE_DATE               "2026-04-01"
#define DEVICE_NAME                 "BatDisulfator Pro"

#define SYSCLK_FREQ_HZ              72000000UL   /* 72 MHz system clock */
#define UART_BAUDRATE               115200UL     /* Debug UART baud rate */
#define UART_TELEMETRY_INTERVAL_MS  100          /* Telemetry streaming interval */
#define LCD_UPDATE_INTERVAL_MS      1000         /* Display refresh (1 second) */
#define ADC_SAMPLE_INTERVAL_MS      10           /* ADC sampling interval */
#define SAFETY_CHECK_INTERVAL_MS    10           /* Safety monitor interval */

/* ============================================================================
 * POWER SUPPLY CONFIGURATION
 * Switching PSU: 12V-15V / 50A (replaces transformer + rectifier)
 * ========================================================================== */
#define PSU_TYPE_SWITCHING          1            /* 1 = switching PSU, 0 = transformer */
#define PSU_NOMINAL_VOLTAGE_V       15.0f        /* PSU nominal output voltage */
#define PSU_INPUT_MIN_V             12.0f        /* Minimum acceptable PSU voltage */
#define PSU_INPUT_MAX_V             15.5f        /* Maximum acceptable PSU voltage */
#define PSU_MAX_CURRENT_A           50.0f        /* PSU maximum rated current */
#define PSU_MONITOR_ENABLE          1            /* Enable PSU voltage monitoring */

/* ============================================================================
 * CHARGING PARAMETERS (Adjustable via menu)
 * ========================================================================== */

/* --- Charging Current (Ampere) --- */
#define CHARGE_CURRENT_MIN_A        5            /* Minimum charging current */
#define CHARGE_CURRENT_MAX_A        30           /* Maximum charging current (PSU 50A, hw limited 30A) */
#define CHARGE_CURRENT_STEP_A       1            /* Adjustment step */
#define CHARGE_CURRENT_DEFAULT_A    15           /* Factory default */

/* --- Target Voltage (Volt) --- */
#define TARGET_VOLTAGE_MIN_V        14.0f        /* Minimum target voltage */
#define TARGET_VOLTAGE_MAX_V        14.8f        /* Maximum target voltage */
#define TARGET_VOLTAGE_STEP_V       0.1f         /* Adjustment step */
#define TARGET_VOLTAGE_DEFAULT_V    14.4f        /* Factory default */

/* --- Float/Equalization Voltage (Volt) --- */
#define FLOAT_VOLTAGE_MIN_V         13.6f        /* Minimum float voltage */
#define FLOAT_VOLTAGE_MAX_V         13.8f        /* Maximum float voltage */
#define FLOAT_VOLTAGE_STEP_V        0.1f         /* Adjustment step */
#define FLOAT_VOLTAGE_DEFAULT_V     13.8f        /* Factory default */

/* --- Pulse Frequency (kHz) --- */
#define PULSE_FREQ_MIN_KHZ          3            /* Minimum pulse frequency */
#define PULSE_FREQ_MAX_KHZ          10           /* Maximum pulse frequency */
#define PULSE_FREQ_STEP_KHZ         1            /* Adjustment step */
#define PULSE_FREQ_DEFAULT_KHZ      5            /* Factory default */

/* --- Pulse Interval (Seconds) --- */
#define PULSE_INTERVAL_MIN_S        2            /* Minimum pulse interval */
#define PULSE_INTERVAL_MAX_S        10           /* Maximum pulse interval */
#define PULSE_INTERVAL_STEP_S       1            /* Adjustment step */
#define PULSE_INTERVAL_DEFAULT_S    3            /* Factory default */

/* --- Pulse Width / Duty Cycle (%) --- */
#define PULSE_WIDTH_MIN_PCT         20           /* Minimum duty cycle */
#define PULSE_WIDTH_MAX_PCT         80           /* Maximum duty cycle */
#define PULSE_WIDTH_STEP_PCT        5            /* Adjustment step */
#define PULSE_WIDTH_DEFAULT_PCT     50           /* Factory default */

/* --- Temperature Threshold (°C) --- */
#define TEMP_THRESHOLD_MIN_C        40           /* Minimum temperature threshold */
#define TEMP_THRESHOLD_MAX_C        65           /* Maximum temperature threshold */
#define TEMP_THRESHOLD_STEP_C       1            /* Adjustment step */
#define TEMP_THRESHOLD_DEFAULT_C    55           /* Factory default */

/* --- Charging Timeout (Hours) --- */
#define CHARGE_TIMEOUT_MIN_HR       1            /* Minimum timeout */
#define CHARGE_TIMEOUT_MAX_HR       72           /* Maximum timeout */
#define CHARGE_TIMEOUT_STEP_HR      1            /* Adjustment step */
#define CHARGE_TIMEOUT_DEFAULT_HR   24           /* Factory default */

/* --- Soft-Start Time (Seconds) --- */
#define SOFTSTART_TIME_MIN_S        2            /* Minimum soft-start duration */
#define SOFTSTART_TIME_MAX_S        10           /* Maximum soft-start duration */
#define SOFTSTART_TIME_STEP_S       1            /* Adjustment step */
#define SOFTSTART_TIME_DEFAULT_S    5            /* Factory default */

/* ============================================================================
 * PROTECTION THRESHOLDS
 * ========================================================================== */
#define OCP_THRESHOLD_A             35.0f        /* Over-current protection (35A) */
#define OVP_THRESHOLD_V             15.0f        /* Over-voltage protection (15V) */
#define BATT_LOW_VOLTAGE_V          10.0f        /* Minimum battery voltage to start */
#define BATT_REVERSE_VOLTAGE_V      0.5f         /* Reverse polarity threshold */
#define OTP_HYSTERESIS_C            5.0f         /* Temperature hysteresis (re-enable 5°C below threshold) */
#define OCP_RESPONSE_MS             10           /* Over-current response time */
#define PSU_UNDERVOLTAGE_V          11.5f        /* PSU under-voltage shutdown */
#define PSU_OVERVOLTAGE_V           15.5f        /* PSU over-voltage shutdown */

/* ============================================================================
 * BATTERY CAPACITY PRESETS (Ah)
 * ========================================================================== */
#define BATT_CAPACITY_PRESET_COUNT  6
#define BATT_CAPACITY_PRESET_7AH    7
#define BATT_CAPACITY_PRESET_10AH   10
#define BATT_CAPACITY_PRESET_20AH   20
#define BATT_CAPACITY_PRESET_40AH   40
#define BATT_CAPACITY_PRESET_60AH   60
#define BATT_CAPACITY_PRESET_100AH  100
#define BATT_CAPACITY_DEFAULT_AH    60           /* Default: 60Ah automotive */
#define BATT_CAPACITY_CUSTOM_MAX_AH 200          /* Max custom capacity */

/* ============================================================================
 * ADC CONFIGURATION
 * ========================================================================== */
#define ADC_RESOLUTION_BITS         12           /* 12-bit ADC */
#define ADC_MAX_VALUE               4095         /* 2^12 - 1 */
#define ADC_VREF_V                  3.3f         /* ADC reference voltage */
#define ADC_FILTER_SAMPLES          16           /* Moving average samples */
#define ADC_OVERSAMPLE_COUNT        8            /* Oversampling for noise reduction */

/* Voltage divider for battery voltage measurement: 20kΩ / 10kΩ */
#define VBAT_DIVIDER_R1_OHM         20000.0f    /* Upper resistor */
#define VBAT_DIVIDER_R2_OHM         10000.0f    /* Lower resistor */
#define VBAT_DIVIDER_RATIO          ((VBAT_DIVIDER_R1_OHM + VBAT_DIVIDER_R2_OHM) / VBAT_DIVIDER_R2_OHM)
#define VBAT_CALIBRATION_FACTOR     1.0f        /* Calibration multiplier (adjust via cal procedure) */

/* ACS712 30A current sensor */
#define ACS712_SENSITIVITY_MV_PER_A 66.0f       /* ACS712-30A: 66mV/A */
#define ACS712_ZERO_OFFSET_V        2.5f         /* Zero-current output (2.5V for ±30A version) */
#define CURRENT_CALIBRATION_FACTOR  1.0f        /* Calibration multiplier */

/* NTC 10kΩ thermistor (Steinhart-Hart) */
#define NTC_NOMINAL_R_OHM           10000.0f    /* Nominal resistance at 25°C */
#define NTC_BETA_K                  3950.0f     /* Beta coefficient */
#define NTC_NOMINAL_TEMP_C          25.0f       /* Nominal temperature */
#define NTC_SERIES_R_OHM            10000.0f    /* Series resistor for voltage divider */

/* ============================================================================
 * PWM / TL494 CONFIGURATION
 * ========================================================================== */
#define PWM_FREQUENCY_HZ            20000        /* Main PWM frequency (20kHz switching) */
#define PWM_TIMER                   TIM1         /* Timer used for PWM */
#define PWM_CHANNEL                 TIM_CHANNEL_1
#define PWM_MIN_DUTY_PCT            0            /* Minimum duty cycle (%) */
#define PWM_MAX_DUTY_PCT            95           /* Maximum duty cycle (%) - limit headroom */
#define PWM_SOFTSTART_RAMP_MS       100          /* PWM ramp step interval during soft-start */

/* Inductor specification */
#define INDUCTOR_VALUE_UH           470          /* Inductance value (µH) */
#define INDUCTOR_CURRENT_RATING_A   10           /* Inductor current rating */

/* ============================================================================
 * GPIO PIN ASSIGNMENTS (STM32F103C8T6 Blue Pill)
 * ========================================================================== */

/* Buttons */
#define BTN_START_PIN               GPIO_PIN_0
#define BTN_START_PORT              GPIOA
#define BTN_STOP_PIN                GPIO_PIN_1
#define BTN_STOP_PORT               GPIOA
#define BTN_MODE_PIN                GPIO_PIN_2
#define BTN_MODE_PORT               GPIOA
#define BTN_MENU_PIN                GPIO_PIN_3
#define BTN_MENU_PORT               GPIOA

/* Status LEDs */
#define LED_GREEN_PIN               GPIO_PIN_4   /* OK / Ready */
#define LED_GREEN_PORT              GPIOA
#define LED_BLUE_PIN                GPIO_PIN_5   /* Charging */
#define LED_BLUE_PORT               GPIOA
#define LED_RED_PIN                 GPIO_PIN_6   /* Fault */
#define LED_RED_PORT                GPIOA

/* Buzzer */
#define BUZZER_PIN                  GPIO_PIN_7
#define BUZZER_PORT                 GPIOA

/* LCD I2C (I2C1: PB6=SCL, PB7=SDA) */
#define LCD_I2C                     I2C1
#define LCD_I2C_ADDRESS             0x27         /* Default PCF8574 I2C address */
#define LCD_COLS                    16
#define LCD_ROWS                    2

/* ADC Channels */
#define ADC_CHANNEL_VBAT            ADC_CHANNEL_0  /* PA0 - Battery voltage */
#define ADC_CHANNEL_IBAT            ADC_CHANNEL_1  /* PA1 - Battery current (ACS712) */
#define ADC_CHANNEL_TEMP            ADC_CHANNEL_2  /* PA2 - NTC thermistor */
#define ADC_CHANNEL_VPSU            ADC_CHANNEL_3  /* PA3 - PSU input voltage */

/* PWM Output to TL494 */
#define PWM_OUTPUT_PIN              GPIO_PIN_8   /* PA8 - TIM1_CH1 */
#define PWM_OUTPUT_PORT             GPIOA

/* Fault Input (from IR2104 SD pin or OCP comparator) */
#define FAULT_INPUT_PIN             GPIO_PIN_9
#define FAULT_INPUT_PORT            GPIOA

/* Reverse Polarity Detection */
#define REVERSE_DETECT_PIN          GPIO_PIN_10
#define REVERSE_DETECT_PORT         GPIOA

/* ============================================================================
 * EEPROM / FLASH EMULATION CONFIGURATION
 * ========================================================================== */
#define EEPROM_PAGE_SIZE            1024         /* Flash page size (1KB for STM32F103) */
#define EEPROM_PAGE0_BASE           0x0801F000   /* Page 0 start address */
#define EEPROM_PAGE1_BASE           0x0801F400   /* Page 1 start address */
#define EEPROM_MAX_PROFILES         5            /* Number of storable profiles */
#define EEPROM_CRC_POLY             0x04C11DB7   /* CRC32 polynomial */
#define EEPROM_MAGIC_WORD           0xABCD1234   /* Magic number for data validation */
#define EEPROM_VERSION              0x0200       /* Data structure version */

/* ============================================================================
 * WATCHDOG CONFIGURATION
 * ========================================================================== */
#define IWDG_PRESCALER              IWDG_PRESCALER_64
#define IWDG_RELOAD_VALUE           3124         /* ~2 second timeout at 64 prescaler, 40kHz LSI */

/* ============================================================================
 * CHARGING STATE MACHINE TIMING
 * ========================================================================== */
#define CHARGE_COMPLETE_HOLD_MS     5000         /* Hold at target voltage before marking complete */
#define FLOAT_PULSE_INTERVAL_MS     10000        /* Float mode: pulse every 10 seconds */
#define DISULF_PULSE_DURATION_MS    100          /* Disulfation: pulse burst duration */
#define BATT_DETECT_DELAY_MS        500          /* Delay before battery voltage check */
#define FAULT_RECOVERY_DELAY_MS     3000         /* Delay before retry after fault */

/* ============================================================================
 * DISPLAY MESSAGES
 * ========================================================================== */
#define MSG_READY                   "READY       "
#define MSG_CHARGING                "CHARGING... "
#define MSG_DISULFATING             "DISULFATING "
#define MSG_FLOAT                   "FLOAT MODE  "
#define MSG_COMPLETE                "COMPLETE!   "
#define MSG_FAULT                   "** FAULT ** "
#define MSG_NO_BATTERY              "NO BATTERY  "
#define MSG_REVERSE_POL             "REV POLARITY"
#define MSG_OVERCURRENT             "OVER CURRENT"
#define MSG_OVERVOLTAGE             "OVER VOLTAGE"
#define MSG_OVERTEMP                "OVER TEMP!  "
#define MSG_TIMEOUT                 "TIMEOUT     "
#define MSG_LOW_VOLTAGE             "LOW VOLTAGE "

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_H */
