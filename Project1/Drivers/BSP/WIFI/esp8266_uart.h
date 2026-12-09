/*
 * ESP8266 串口接口：USART3，PB10 发送、PB11 接收，115200、8N1。
 * 主循环用 Printf 发指令，用 RX_Read 取走中断收到的数据，应用层负责拼接 MQTT 消息。
 */
#ifndef __ESP8266_UART_H
#define __ESP8266_UART_H

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "stdarg.h"
#include "string.h"

/* 接收缓冲容量包含结尾的 0；串口接收块不等同于完整 MQTT 消息。 */
#define UART_RX_BUF_SIZE 2048
#define UART_TX_BUF_SIZE 512

/* 配置 USART3，并启动基于空闲事件和中断的接收。 */
void ESP8266_UART_Init(void);
/* 将格式化文本阻塞发送给 ESP8266，不是打印到电脑的调试串口。 */
void ESP8266_UART_Printf(char *fmt,...);
/* 最多取出 capacity 字节，返回实际长度；out 需有效，输出不保证以字符串 0 结尾。 */
uint16_t ESP8266_UART_RX_Read(uint8_t *out,uint16_t capacity);

#endif
