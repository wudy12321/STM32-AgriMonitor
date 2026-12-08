#include "light.h"
#include <stddef.h>

static ADC_HandleTypeDef light_adc;
static uint8_t light_ready;

uint8_t Light_Init(void)
{
    RCC_PeriphCLKInitTypeDef clock = {0};
    GPIO_InitTypeDef gpio = {0};
    ADC_ChannelConfTypeDef channel = {0};

    light_ready = 0;

    clock.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    clock.AdcClockSelection = RCC_ADCPCLK2_DIV6;
    if (HAL_RCCEx_PeriphCLKConfig(&clock) != HAL_OK)
    {
        return ERROR;
    }
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);

    light_adc.Instance = ADC1;
    light_adc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    light_adc.Init.ScanConvMode = ADC_SCAN_DISABLE;
    light_adc.Init.ContinuousConvMode = DISABLE;
    light_adc.Init.DiscontinuousConvMode = DISABLE;
    light_adc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    light_adc.Init.NbrOfConversion = 1;
    if (HAL_ADC_Init(&light_adc) != HAL_OK)
    {
        return ERROR;
    }

    channel.Channel = ADC_CHANNEL_1;
    channel.Rank = ADC_REGULAR_RANK_1;
    channel.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
    if (HAL_ADC_ConfigChannel(&light_adc, &channel) != HAL_OK)
    {
        return ERROR;
    }
    if (HAL_ADCEx_Calibration_Start(&light_adc) != HAL_OK)
    {
        return ERROR;
    }
    light_ready = 1;
    return SUCCESS;
}

uint8_t Light_ReadRaw(uint16_t *value)
{
    uint32_t sum = 0;
    uint8_t sample;

    if (value == NULL || !light_ready)
    {
        return ERROR;
    }
    for (sample = 0; sample < 8; sample++)
    {
        if (HAL_ADC_Start(&light_adc) != HAL_OK)
        {
            return ERROR;
        }
        if (HAL_ADC_PollForConversion(&light_adc, 10) != HAL_OK)
        {
            HAL_ADC_Stop(&light_adc);
            return ERROR;
        }
        sum += HAL_ADC_GetValue(&light_adc);
        if (HAL_ADC_Stop(&light_adc) != HAL_OK)
        {
            return ERROR;
        }
    }
    *value = (uint16_t)((sum + 4) / 8);
    return SUCCESS;
}
