/*
 * 历史 OLED 的 I2C1 驱动接口，g_i2c_handle 保存 HAL 配置和状态。
 */
#ifndef __I2C_H
#define __I2C_H

//引入基础依赖
#include "./SYSTEM/sys/sys.h"

//定义句柄
extern I2C_HandleTypeDef g_i2c_handle;

//初始化
void I2C_Init(void);

#endif
