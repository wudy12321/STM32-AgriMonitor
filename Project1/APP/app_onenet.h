/*
 * OneNET 应用层接口：主程序只负责调用这里的接口，AT 收发和 JSON 解析在 .c 文件中完成。
 */
#ifndef APP_ONENET_H
#define APP_ONENET_H

#include <stdint.h>

/* 一轮传感器读数。数值与“是否有效”分开保存，防止读取失败时把旧值误当成新值。 */
typedef struct
{
    /* temperature：整数摄氏度；humidity：相对湿度百分比；light：0～4095 的 ADC 原始值。 */
    uint8_t temperature;
    uint8_t humidity;
    uint16_t light;
    /* 标志为 1 才上报对应传感器；温度和湿度共用同一组 DHT11 校验结果。 */
    uint8_t dht_valid;
    uint8_t light_valid;
} EnvironmentReading;

/* 发送一条 AT 指令并等待 OK；timeout_ms 单位为毫秒，成功返回 SUCCESS，失败返回 ERROR。 */
uint8_t AppOneNet_Command(char *command, uint32_t timeout_ms);
/* 订阅本设备的上报应答和属性设置主题。 */
uint8_t AppOneNet_Subscribe(void);
/* 上报有效读数和 LED 状态；reading 为 NULL 时只报 LED。收到平台 code=200 才返回 SUCCESS。 */
uint8_t AppOneNet_Publish(const EnvironmentReading *reading);
/* 在主循环频繁调用：读串口、发送排队的指令应答，必要时同步 LED 最新状态。 */
void AppOneNet_Service(void);

#endif
