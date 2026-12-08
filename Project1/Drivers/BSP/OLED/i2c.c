/*
 * 历史 OLED 示例的硬件 I2C1：PB6 为 SCL，PB7 为 SDA，速率 100 kHz；当前 Project1 不调用。
 */
#include "i2c.h"

//定义句柄
I2C_HandleTypeDef g_i2c_handle;

//初始化
void I2C_Init(void)
{
	//配置i2c外设
	g_i2c_handle.Instance = I2C1;
	//配置参数
	//地址模式:7bit
	g_i2c_handle.Init.AddressingMode =I2C_ADDRESSINGMODE_7BIT ;
	//时钟速率:100KHz
	g_i2c_handle.Init.ClockSpeed =100000;
	//禁用双地址模式
	g_i2c_handle.Init.DualAddressMode =I2C_DUALADDRESS_DISABLE ;
	//快速模式的高低电平比例
	g_i2c_handle.Init.DutyCycle =I2C_DUTYCYCLE_2 ;
	//不响应广播信号
	g_i2c_handle.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE ;
	//允许从机拉伸时钟
	g_i2c_handle.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE ;
	//两个从地址
	g_i2c_handle.Init.OwnAddress1 = 0 ;
	g_i2c_handle.Init.OwnAddress2 = 0 ;
	HAL_I2C_Init(&g_i2c_handle);
	
}

//i2c硬件初始化
/* HAL_I2C_Init 会调用这个底层回调，配置外设时钟以及复用开漏引脚。 */
void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
	GPIO_InitTypeDef gpio_struct;
	
	if(hi2c->Instance == I2C1)
	{
		//时钟使能
		__HAL_RCC_I2C1_CLK_ENABLE();
		__HAL_RCC_GPIOB_CLK_ENABLE();
		
		//引脚工作模式
		//复用开漏
		gpio_struct.Mode = GPIO_MODE_AF_OD;
		//引脚
		gpio_struct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
		gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
		HAL_GPIO_Init(GPIOB,&gpio_struct);
	}
}
