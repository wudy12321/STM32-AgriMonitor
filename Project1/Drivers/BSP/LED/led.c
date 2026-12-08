/*
 * PC13 板载用户 LED：低电平点亮、高电平熄灭；用来演示云端补光开关控制。
 */
#include "./BSP/LED/led.h"

/* 保存程序设置的开关状态：1 是亮、0 是灭，云端上报直接使用它；没有独立亮度反馈传感器。 */
uint8_t led_state = 0;

/* 先把输出锁存值设为高，再切换为输出模式，使 LED 初始化时保持熄灭。 */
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

/* 点亮实物灯的同时更新软件状态，避免“灯亮了但上报仍为关”的不一致。 */
void LED_On(void)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_RESET);
		led_state = 1;
}

/* 关灯：PC13 输出高电平，软件状态置 0。 */
void LED_Off(void)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_SET);
		led_state = 0;
}

/* 翻转引脚电平，也同步翻转软件状态；旧示例按键控制会用到。 */
void LED_Toggle(void)
{
    HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_13);
		led_state = !led_state;
}
