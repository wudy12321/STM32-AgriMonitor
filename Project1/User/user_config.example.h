#ifndef __USER_CONFIG_H
#define __USER_CONFIG_H

/* Copy this file to user_config.h and enter your own connection settings. */
#define WIFI_SSID "YOUR_2G4_WIFI"
#define WIFI_PWD  "YOUR_WIFI_PASSWORD"

#define ONENET_PROID       "YOUR_PRODUCT_ID"
#define ONENET_DEVICE_NAME "YOUR_DEVICE_NAME"
/* OneNET device MQTT authentication token, including its expiry and signature. */
#define ONENET_ACCESS_KEY  "YOUR_DEVICE_TOKEN"

#define ONENET_MQTT_TCP_SERVER "mqtts.heclouds.com"
#define ONENET_MQTT_TCP_PORT   1883
#define ONENET_MQTT_KEEP_ALIVE 60

/* Used by the historical weather example. */
#define WEATHER_API_KEY "YOUR_WEATHER_API_KEY"

#endif
