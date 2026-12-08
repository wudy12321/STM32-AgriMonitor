/*
 * 光敏模块 AO 接 PA1（ADC1 通道 1），模块使用 3.3V 供电。
 * 输出是 12 位 ADC 原始值，不是照度 lux；明暗与数值的对应方向以具体模块实测为准。
 */
#include "light.h"
#include <stddef.h>

/* 句柄保存 ADC 配置；light_ready 只有初始化与校准均成功后才置 1。 */
static ADC_HandleTypeDef light_adc;
static uint8_t light_ready;

/* 配置 ADC 时钟、模拟输入引脚和单次转换模式；任一步失败都返回 ERROR。 */
uint8_t Light_Init(void)
{
    RCC_PeriphCLKInitTypeDef clock = {0};
    GPIO_InitTypeDef gpio = {0};
    ADC_ChannelConfTypeDef channel = {0};

    light_ready = 0;

    clock.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    /* APB2 为 72 MHz，六分频后 ADC 时钟为 12 MHz。 */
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
    /* 每次由软件触发一笔转换，不启动连续扫描。 */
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
    /* 选较长采样时间，让光敏分压信号有更充足的时间给 ADC 内部电容充电。 */
    channel.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
    if (HAL_ADC_ConfigChannel(&light_adc, &channel) != HAL_OK)
    {
        return ERROR;
    }
    /* 上电校准用于减小 ADC 自身偏差，不等于把模块标定成照度计。 */
    if (HAL_ADCEx_Calibration_Start(&light_adc) != HAL_OK)
    {
        return ERROR;
    }
    light_ready = 1;
    return SUCCESS;
}

/* value 指向输出位置；仅成功完成八次采样后才更新，范围为 0～4095。 */
uint8_t Light_ReadRaw(uint16_t *value)
{
    uint32_t sum = 0;
    uint8_t sample;

    if (value == NULL || !light_ready)
    {
        return ERROR;
    }
    /* 连续取八次平均以减小随机抖动；每次转换最多等十毫秒，失败立即结束。 */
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
    /* 除八之前加四，实现正整数平均值的四舍五入。 */
    *value = (uint16_t)((sum + 4) / 8);
    return SUCCESS;
}
