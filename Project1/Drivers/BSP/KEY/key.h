#ifndef __KEY_H
#define __KEY_H

//引入基础依赖
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"

//初始化
extern volatile uint8_t key_press_pending;

void KEY_Init(void);

#endif
