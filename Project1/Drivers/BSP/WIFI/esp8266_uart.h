#ifndef __ESP8266_UART_H
#define __ESP8266_UART_H

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "stdarg.h"
#include "string.h"

#define UART_RX_BUF_SIZE 2048
#define UART_TX_BUF_SIZE 512

void ESP8266_UART_Init(void);

void ESP8266_UART_Printf(char * fmt,...);

uint8_t ESP8266_UART_Send_AT_Cmd(
	char * cmd,
	char * ack,
	uint16_t delaytime,
	uint16_t timeout
);

void ESP8266_UART_RX_BUF_Reset(void);
uint16_t ESP8266_UART_RX_Read(uint8_t *out,uint16_t capacity);

uint8_t * ESP8266_UART_RX_Get_Frame(void);

uint16_t ESP8266_UART_RX_Get_Frame_Len(void);

#endif
	
	
