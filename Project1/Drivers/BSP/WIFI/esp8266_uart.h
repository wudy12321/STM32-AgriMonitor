/*
 * ESP8266 串口接口。当前 OneNET 应用使用 Printf 发指令、RX_Read 消费接收字节。
 */
#ifndef __ESP8266_UART_H
#define __ESP8266_UART_H

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "stdarg.h"
#include "string.h"

/* 接收容量包含结尾的 0；接收块与 MQTT 消息边界并不一定相同。 */
#define UART_RX_BUF_SIZE 2048
#define UART_TX_BUF_SIZE 512

void ESP8266_UART_Init(void);

/* 按 printf 格式组装后阻塞发送到 ESP8266，不是打印到电脑调试串口。 */
void ESP8266_UART_Printf(char * fmt,...);

uint8_t ESP8266_UART_Send_AT_Cmd(
	char * cmd,
	char * ack,
	uint16_t delaytime,
	uint16_t timeout
);

/* Reset 会丢弃尚未处理的数据；新应用不在每条 AT 指令前清掉 MQTT 字节流。 */
void ESP8266_UART_RX_BUF_Reset(void);
/* 返回实际取出的字节数；调用方按长度处理，输出本身不承诺以字符串 0 结尾。 */
uint16_t ESP8266_UART_RX_Read(uint8_t *out,uint16_t capacity);

uint8_t * ESP8266_UART_RX_Get_Frame(void);

uint16_t ESP8266_UART_RX_Get_Frame_Len(void);

#endif
	
	
