/*
 * 早期按键练习代码，未用于当前工程。
 * 初始化会关闭 SWJ 并占用 PA13/PA14 等引脚，不适用于当前需要 ST-Link/SWD 的接线。
 */
#include "key_demo.h"

void KEY_Demo_Init(void)
{
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_AFIO_CLK_ENABLE();
	__HAL_AFIO_REMAP_SWJ_DISABLE();
	
	GPIO_InitTypeDef gpio_struct;
	gpio_struct.Mode = GPIO_MODE_INPUT;
	gpio_struct.Pin = GPIO_PIN_15 | GPIO_PIN_14 | GPIO_PIN_13 | GPIO_PIN_12;
	gpio_struct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOA,&gpio_struct);
	
}

/* 这里只保留空函数壳，没有实现按键扫描行为。 */
void KEY_Scan(uint8_t mode)
{
	
}