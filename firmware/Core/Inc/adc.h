/**
 ******************************************************************************
 * @file    adc.h
 * @brief   ADC sampling and digital filtering interface
 ******************************************************************************
 */

#ifndef ADC_H
#define ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * ADC CHANNEL INDEX
 * ========================================================================== */
typedef enum {
    ADC_CH_VBAT  = 0,   /* Battery voltage (via 20k/10k divider) */
    ADC_CH_IBAT  = 1,   /* Battery current (ACS712 30A) */
    ADC_CH_TEMP  = 2,   /* Temperature (NTC 10kΩ) */
    ADC_CH_VPSU  = 3,   /* PSU input voltage monitor */
    ADC_CH_COUNT = 4
} AdcChannel_t;

/* ============================================================================
 * ADC RAW DATA STRUCTURE
 * ========================================================================== */
typedef struct {
    uint16_t raw[ADC_CH_COUNT];        /* Raw 12-bit ADC values */
    uint16_t filtered[ADC_CH_COUNT];   /* Moving-average filtered values */
} AdcData_t;

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ========================================================================== */

/**
 * @brief  Initialize ADC peripheral and DMA
 */
void ADC_Init(void);

/**
 * @brief  Start continuous ADC sampling (DMA-driven)
 */
void ADC_StartSampling(void);

/**
 * @brief  Stop ADC sampling
 */
void ADC_StopSampling(void);

/**
 * @brief  Update digital filter - call every ADC_SAMPLE_INTERVAL_MS
 */
void ADC_UpdateFilter(void);

/**
 * @brief  Get filtered ADC value for a channel
 * @param  ch  ADC channel index
 * @retval Filtered 12-bit ADC value (0-4095)
 */
uint16_t ADC_GetFiltered(AdcChannel_t ch);

/**
 * @brief  Get raw ADC value for a channel
 * @param  ch  ADC channel index
 * @retval Raw 12-bit ADC value (0-4095)
 */
uint16_t ADC_GetRaw(AdcChannel_t ch);

/**
 * @brief  Check if ADC data is valid/ready
 * @retval true if valid data available
 */
bool ADC_IsReady(void);

#ifdef __cplusplus
}
#endif

#endif /* ADC_H */
