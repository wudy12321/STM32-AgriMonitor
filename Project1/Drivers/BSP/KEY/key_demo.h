/*
 * 早期按键练习接口，未用于当前工程；KEY_Scan 在对应 .c 中是空实现。
 */
#ifndef __KEY_DEMO_H
#define __KEY_DEMO_H

#include "./SYSTEM/sys/sys.h"

void KEY_Demo_Init(void);
void KEY_Scan(uint8_t mode);

#endif