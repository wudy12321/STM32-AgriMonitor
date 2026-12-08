/*
 * 光照采集接口：先初始化，再读取原始值，调用方检查 SUCCESS/ERROR。
 */
#ifndef LIGHT_H
#define LIGHT_H

#include "./SYSTEM/sys/sys.h"

/* AO→PA1，VCC→3.3V；Light_ReadRaw 通过输出指针返回 0～4095 的八次采样平均值。 */
uint8_t Light_Init(void);
uint8_t Light_ReadRaw(uint16_t *value);

#endif
