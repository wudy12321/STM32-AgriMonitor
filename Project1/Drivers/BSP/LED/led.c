#include "./BSP/LED/led.h"

uint8_t led_state = 0;

void LED_Init(void)
{
   __HAL_RCC_GPIOC_CLK_ENABLE();
    
   GPIO_InitTypeDef g_struct = {0};
   HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
   g_struct.Mode = GPIO_MODE_OUTPUT_PP;
   g_struct.Pin = GPIO_PIN_13;
   g_struct.Pull = GPIO_NOPULL;
   g_struct.Speed = GPIO_SPEED_FREQ_LOW;
    
   HAL_GPIO_Init(GPIOC,&g_struct);
	
	 LED_Off();
}

void LED_On(void)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_RESET);
		led_state = 1;
}

void LED_Off(void)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_SET);
		led_state = 0;
}

void LED_Toggle(void)
{
    HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_13);
		led_state = !led_state;
}
