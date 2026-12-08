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

void KEY_Scan(uint8_t mode)
{
	
}