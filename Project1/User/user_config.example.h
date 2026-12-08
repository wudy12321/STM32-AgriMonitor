/*
 * 接入配置模板：先复制为同目录 user_config.h，再填写自己的参数。
 * user_config.h 被 Git 忽略；不要把真实密码、Token 或 API Key 填入此模板提交。
 */
#ifndef __USER_CONFIG_H
#define __USER_CONFIG_H

/* Wi-Fi 名称区分大小写，需要能上网的 2.4 GHz 热点或路由器。 */
#define WIFI_SSID "YOUR_2G4_WIFI"
#define WIFI_PWD  "YOUR_WIFI_PASSWORD"

/* 产品 ID、设备名和 Token 必须属于同一个 OneNET 设备。 */
#define ONENET_PROID       "YOUR_PRODUCT_ID"
#define ONENET_DEVICE_NAME "YOUR_DEVICE_NAME"
/* 这里填写 OneNET 设备 MQTT 登录 Token，包含有效期和签名，不是直接填写产品 AccessKey。 */
#define ONENET_ACCESS_KEY  "YOUR_DEVICE_TOKEN"

/* 当前接入参数；1883 是普通 MQTT TCP 端口，域名中带 mqtts 不表示这里启用了 TLS。 */
#define ONENET_MQTT_TCP_SERVER "mqtts.heclouds.com"
#define ONENET_MQTT_TCP_PORT   1883
#define ONENET_MQTT_KEEP_ALIVE 60

/* 仅历史天气示例使用；当前传感器采集与 OneNET 演示不需要配置天气接口。 */
#define WEATHER_API_KEY "YOUR_WEATHER_API_KEY"

#endif
