/*
 * 历史课程 MQTT 接口；阅读当前演示时使用 APP/app_onenet.h，避免混淆两套实现。
 */
#ifndef __ONENET_MQTT_H
#define __ONENET_MQTT_H

//引入依赖
#include "./BSP/WIFI/esp8266.h"
#include "./BSP/LED/led.h"
#include "user_config.h"
#include "cJSON.h"


//定义初始化方法
void ONENET_Init(void);
//连接服务器
void ONENET_Connect(void);
//发布
void ONENET_Pub(int16_t temp,uint8_t humi,uint8_t led);
//订阅
void ONENET_Sub(void);
//构建发布数据参数:json格式
void ONENET_Build_Pub_Params(char * buf,int16_t temp,uint8_t humi,uint8_t led);
//解析下发指令
//isUpdate:解析指令之后，是否更改了设备状态，用于oled屏幕的更新
void ONENET_Process_CMD(uint8_t * isUpdate);
	
#endif
