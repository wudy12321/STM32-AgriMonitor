#include "key.h"

volatile uint8_t key_press_pending = 0;

void KEY_Init()
{
		//时钟使能
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
    
    //配置GPIO工作模式
    GPIO_InitTypeDef gpio_struct = {0};
    //输入模式
    gpio_struct.Mode = GPIO_MODE_IT_FALLING;
    //按键引脚
    gpio_struct.Pin = GPIO_PIN_12;
    gpio_struct.Pull = GPIO_PULLUP;
    
    HAL_GPIO_Init(GPIOA,&gpio_struct);
	
		HAL_NVIC_SetPriority(EXTI15_10_IRQn,3,0);
		HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void EXTI15_10_IRQHandler()
{
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin==GPIO_PIN_12)
	{
		key_press_pending = 1;
	}
}

