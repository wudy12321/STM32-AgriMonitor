/*
 * 板载 LED 接口，先调用 LED_Init；所有开关操作都同步维护 led_state。
 */
#ifndef __LED_H
#define __LED_H

#include "./SYSTEM/sys/sys.h"

/* 逻辑状态：1=开，0=关；与 PC13 引脚电平相反，供云端状态上报读取。 */
extern uint8_t led_state;

void LED_Init(void);
void LED_On(void);
void LED_Off(void);
void LED_Toggle(void);

#endif
