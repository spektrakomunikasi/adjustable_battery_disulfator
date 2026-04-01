/**
 ******************************************************************************
 * @file    adc.c
 * @brief   ADC sampling and digital filtering (12-bit, DMA-driven)
 ******************************************************************************
 */

#include "adc.h"
#include "config.h"
#include "main.h"
#include <string.h>

/* ============================================================================
 * PRIVATE VARIABLES
 * ========================================================================== */
static ADC_HandleTypeDef hadc1;
static DMA_HandleTypeDef hdma_adc1;

/* DMA buffer for 4 channels × ADC_OVERSAMPLE_COUNT oversamples */
static volatile uint16_t s_dmaBuf[ADC_CH_COUNT * ADC_OVERSAMPLE_COUNT];

/* Moving average filter state */
static uint32_t  s_filterSum[ADC_CH_COUNT];
static uint16_t  s_filterBuf[ADC_CH_COUNT][ADC_FILTER_SAMPLES];
static uint8_t   s_filterIdx  = 0;
static uint16_t  s_rawValues[ADC_CH_COUNT];
static uint16_t  s_filteredValues[ADC_CH_COUNT];
static bool      s_adcReady = false;

/* ============================================================================
 * PUBLIC FUNCTIONS
 * ========================================================================== */

void ADC_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    /* Enable clocks */
    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* Configure GPIO pins as analog input:
     * PA0 = VBAT, PA1 = IBAT, PA2 = TEMP, PA3 = VPSU */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin  = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3;
    gpio.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* Configure DMA1 Channel1 for ADC1 */
    hdma_adc1.Instance                 = DMA1_Channel1;
    hdma_adc1.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_adc1.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_adc1.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc1.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;
    hdma_adc1.Init.Mode                = DMA_CIRCULAR;
    hdma_adc1.Init.Priority            = DMA_PRIORITY_HIGH;
    HAL_DMA_Init(&hdma_adc1);

    /* Configure ADC1 */
    hadc1.Instance                   = ADC1;
    hadc1.Init.ScanConvMode          = ADC_SCAN_ENABLE;
    hadc1.Init.ContinuousConvMode    = ENABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = ADC_CH_COUNT;
    HAL_ADC_Init(&hadc1);

    /* Link DMA */
    __HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc1);

    /* Configure channels */
    const uint32_t channels[ADC_CH_COUNT] = {
        ADC_CHANNEL_0,  /* PA0 = VBAT */
        ADC_CHANNEL_1,  /* PA1 = IBAT */
        ADC_CHANNEL_2,  /* PA2 = TEMP */
        ADC_CHANNEL_3   /* PA3 = VPSU */
    };

    for (uint8_t i = 0; i < ADC_CH_COUNT; i++) {
        sConfig.Channel      = channels[i];
        sConfig.Rank         = i + 1;
        sConfig.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;  /* Slow sampling for accuracy */
        HAL_ADC_ConfigChannel(&hadc1, &sConfig);
    }

    /* Initialize filter buffers to zero */
    memset(s_filterBuf,  0, sizeof(s_filterBuf));
    memset(s_filterSum,  0, sizeof(s_filterSum));
    memset(s_rawValues,  0, sizeof(s_rawValues));
    memset(s_filteredValues, 0, sizeof(s_filteredValues));

    /* Calibrate ADC */
    HAL_ADCEx_Calibration_Start(&hadc1);
}

void ADC_StartSampling(void)
{
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)s_dmaBuf,
                      ADC_CH_COUNT * ADC_OVERSAMPLE_COUNT);
    s_adcReady = true;
}

void ADC_StopSampling(void)
{
    HAL_ADC_Stop_DMA(&hadc1);
    s_adcReady = false;
}

void ADC_UpdateFilter(void)
{
    if (!s_adcReady) return;

    /* Average oversamples for each channel */
    for (uint8_t ch = 0; ch < ADC_CH_COUNT; ch++) {
        uint32_t sum = 0;
        for (uint8_t s = 0; s < ADC_OVERSAMPLE_COUNT; s++) {
            sum += s_dmaBuf[ch + s * ADC_CH_COUNT];
        }
        uint16_t avg = (uint16_t)(sum / ADC_OVERSAMPLE_COUNT);
        s_rawValues[ch] = avg;

        /* Update moving average filter */
        s_filterSum[ch] -= s_filterBuf[ch][s_filterIdx];
        s_filterBuf[ch][s_filterIdx] = avg;
        s_filterSum[ch] += avg;
        s_filteredValues[ch] = (uint16_t)(s_filterSum[ch] / ADC_FILTER_SAMPLES);
    }

    s_filterIdx = (s_filterIdx + 1) % ADC_FILTER_SAMPLES;
}

uint16_t ADC_GetFiltered(AdcChannel_t ch)
{
    if (ch >= ADC_CH_COUNT) return 0;
    return s_filteredValues[ch];
}

uint16_t ADC_GetRaw(AdcChannel_t ch)
{
    if (ch >= ADC_CH_COUNT) return 0;
    return s_rawValues[ch];
}

bool ADC_IsReady(void)
{
    return s_adcReady;
}
