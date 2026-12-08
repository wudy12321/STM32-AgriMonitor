/*
 * 历史网络与天气接口声明；当前环境监测主线使用 APP/app_onenet.h。
 */
#ifndef __ESP8266_H
#define __ESP8266_H

#include "stdlib.h"
#include "esp8266_uart.h"
#include "user_config.h"

#define ESP8266_RST_PORT GPIOB
#define ESP8266_RST_PIN  GPIO_PIN_2

#define ESP8266_RST(x) do{ x ? HAL_GPIO_WritePin(ESP8266_RST_PORT,ESP8266_RST_PIN,GPIO_PIN_SET):   \
															 HAL_GPIO_WritePin(ESP8266_RST_PORT,ESP8266_RST_PIN,GPIO_PIN_RESET); \
											 }while(0)


uint8_t ESP8266_HW_Reset(void);

void ESP8266_HW_Init(void);

uint8_t ESP8266_Init(void);

uint8_t ESP8266_Config(void);

void ESP8266_AccessWebSite(void);
uint8_t ESP8266_FetchWeather(int16_t *temperature,uint8_t *humidity);

void ESP8266_Enter_Unvarnished(void);

void ESP8266_Exit_Unvarnished(void);

void ESP8266_Parse_Result(void);

uint16_t find_http_body_start(uint8_t * buf,uint16_t len);

int16_t json_get_string(char * json,char * key,char * out,uint16_t out_len);

void parse_amap_weather_simple(uint8_t * buf);

#endif
