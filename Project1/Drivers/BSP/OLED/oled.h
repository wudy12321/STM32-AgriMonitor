/*
 * 历史 OLED 显示接口；DEV_ADDRESS 为 HAL 使用的左移后一字节地址，0x78 对应七位地址 0x3C。
 */
#ifndef __OLED_H
#define __OLED_H

//引入i2c
#include "i2c.h"

//定义设备地址
#define DEV_ADDRESS 0x78
//定义控制字节:命令模式
#define CMD_MODE 0x00
//定义控制字节:数据模式
#define DATA_MODE 0x40

//初始化
void OLED_Init(void);
//配置地址
void OLED_SetPointer(uint8_t page,uint8_t col);
//清屏
void OLED_Clear(void);
//显示方块
void OLED_ShowTest(void);
//显示测试字符
//x:字符列(0-15)  y:字符页(0-3)
void OLED_ShowTestChar(uint8_t x,uint8_t y);
//显示ascii字符串
void OLED_ShowString(uint8_t x,uint8_t y,uint8_t * str);
//显示数字
void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num);
//显示汉字
//index: 指定要显示汉字的数组索引
void OLED_ShowChinese(uint8_t x,uint8_t y,uint8_t index);
//显示图片
void OLED_ShowBMP_DZ(uint8_t col,uint8_t page);

#endif
