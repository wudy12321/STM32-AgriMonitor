/*
 * DHT11 接线：VCC→3.3V，GND→GND，DAT→PB0。主程序两次读取之间需给传感器留出更新时间。
 */
#ifndef __DHT11_H
#define __DHT11_H

//引入基础依赖
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"

//宏定义
#define DHT11_PORT GPIOB
#define DHT11_PIN GPIO_PIN_0
#define DHT11_CLK_ENABLE() do{__HAL_RCC_GPIOB_CLK_ENABLE();}while(0)

//数据线输出高低电平
#define DHT11_DQ(x) do{ x ? HAL_GPIO_WritePin(DHT11_PORT,DHT11_PIN,GPIO_PIN_SET):\
													  HAL_GPIO_WritePin(DHT11_PORT,DHT11_PIN,GPIO_PIN_RESET);}while(0)
//数据线读取信号
#define DHT11_DQ_READ() HAL_GPIO_ReadPin(DHT11_PORT,DHT11_PIN)
														
//初始化：使能 GPIO 时钟，并把数据线设为上拉输入
void DHT11_Init(void);
//输出模式
void DHT11_Output(void);
//输入模式
void DHT11_Input(void);
														
//发开始信号
void DHT11_Start(void);
//校验从机响应
uint8_t DHT11_Check(void);

//读取单个字节
uint8_t DHT11_ReadByte(void);
//读取一组整数温湿度：temp 和 humi 是输出指针，SUCCESS 表示有效，ERROR 表示失败
uint8_t DHT11_ReadData(uint8_t * temp,uint8_t * humi);

														

#endif
