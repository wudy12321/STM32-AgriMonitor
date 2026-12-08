#include "esp8266_uart.h"

//定义串口句柄
UART_HandleTypeDef g_uart3_handle;
//接收缓冲区
uint8_t uart3_rx_buf[UART_RX_BUF_SIZE];
//定义串口实际接收的长度
volatile uint16_t uart3_rx_len;
//定义串口接收状态
volatile uint16_t uart3_rx_finish;
//定义发送缓冲区
uint8_t uart3_tx_buf[UART_TX_BUF_SIZE];
static uint8_t uart3_rx_chunk[128];

//uart初始化
void ESP8266_UART_Init(void)
{
	//设置外设
	g_uart3_handle.Instance = USART3;
	//配置通讯参数
	//波特率
	g_uart3_handle.Init.BaudRate =115200 ;
	//无硬件流控
	g_uart3_handle.Init.HwFlowCtl =UART_HWCONTROL_NONE ;
	//串口收发模式
	g_uart3_handle.Init.Mode =UART_MODE_TX_RX ;
	//过采样率
	g_uart3_handle.Init.OverSampling = UART_OVERSAMPLING_16 ;
	//无奇偶校验
	g_uart3_handle.Init.Parity = UART_PARITY_NONE ;
	//1位停止位
	g_uart3_handle.Init.StopBits = UART_STOPBITS_1 ;
	//8位字长
	g_uart3_handle.Init.WordLength = UART_WORDLENGTH_8B ;
	//初始化
	HAL_UART_Init(&g_uart3_handle);
	
	//开启基于中断的空闲帧接收
	HAL_UARTEx_ReceiveToIdle_IT(&g_uart3_handle,uart3_rx_chunk,sizeof(uart3_rx_chunk));

}

//定义串口中断
void USART3_IRQHandler()
{
	HAL_UART_IRQHandler(&g_uart3_handle);
}

//基于可变长中断的回调
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if(huart->Instance==USART3)
	{
		uint16_t count = Size;
		uint16_t available = UART_RX_BUF_SIZE - 1 - uart3_rx_len;
		if(count > available) count = available;
		memcpy(uart3_rx_buf + uart3_rx_len,uart3_rx_chunk,count);
		uart3_rx_len += count;
		uart3_rx_buf[uart3_rx_len] = '\0';
		uart3_rx_finish = 1;
		//开启基于中断的空闲帧接收
		HAL_UARTEx_ReceiveToIdle_IT(&g_uart3_handle,uart3_rx_chunk,sizeof(uart3_rx_chunk));
	}
}

//uart打印函数
void ESP8266_UART_Printf(char * fmt,...)
{
	va_list list;
	va_start(list,fmt);
	vsnprintf((char *)uart3_tx_buf,sizeof(uart3_tx_buf),fmt,list);
	va_end(list);
	
	uint16_t len = strlen((char *)uart3_tx_buf);
	HAL_UART_Transmit(&g_uart3_handle,uart3_tx_buf,len,1000);
}

//定义发送AT指令的函数
uint8_t ESP8266_UART_Send_AT_Cmd(
	char * cmd,
	char * ack,
	uint16_t delaytime,
	uint16_t timeout
)
{
	//复位接收状态
	ESP8266_UART_RX_BUF_Reset();
	//发送AT指令
	ESP8266_UART_Printf("%s\r\n",cmd);
	if(ack==NULL || timeout == 0)
	{
		return SUCCESS;
	}
	
	//等待指定时间
	delay_ms(delaytime);
	//定义变量接收响应结果
	uint8_t * ret = NULL;
	//循环等待ESP8266反馈结果
	while(timeout)
	{
		//获取接收的数据
		ret = ESP8266_UART_RX_Get_Frame();
		if(ret!=NULL)
		{
			if(strstr((char *)ret,ack)!=NULL)
			{
				//接收到结果
				return SUCCESS;
			}

		}
		//超时次数递减
		timeout--;
		//继续等待指定时间
		delay_ms(delaytime);
	}
	//返回错误结果
	return ERROR;
}

//重置接收缓冲区
void ESP8266_UART_RX_BUF_Reset(void)
{
	uint32_t state = __get_PRIMASK();
	__disable_irq();
	uart3_rx_len = 0;
	uart3_rx_finish = 0;
	uart3_rx_buf[0] = '\0';
	__set_PRIMASK(state);
}

//返回接收的数据
uint8_t * ESP8266_UART_RX_Get_Frame(void)
{
	if(uart3_rx_finish)
	{
		return uart3_rx_buf;
	}
	return NULL;
}

//返回接收的数据长度
uint16_t ESP8266_UART_RX_Get_Frame_Len(void)
{
	//如果接收状态完成，返回实际接收的数量
	if(uart3_rx_finish)
	{
		return uart3_rx_len;
	}
	return 0;
}

// Consume a stable snapshot while HAL receives into its own staging buffer.
uint16_t ESP8266_UART_RX_Read(uint8_t *out,uint16_t capacity)
{
    uint32_t state = __get_PRIMASK();
    uint16_t count;
    __disable_irq();
    count = uart3_rx_len;
    if(count > capacity) count = capacity;
    memcpy(out,uart3_rx_buf,count);
    uart3_rx_len -= count;
    memmove(uart3_rx_buf,uart3_rx_buf + count,uart3_rx_len);
    uart3_rx_buf[uart3_rx_len] = '\0';
    uart3_rx_finish = uart3_rx_len != 0;
    __set_PRIMASK(state);
    return count;
}
