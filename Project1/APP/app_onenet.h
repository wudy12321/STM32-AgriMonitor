#ifndef APP_ONENET_H
#define APP_ONENET_H

#include <stdint.h>

typedef struct
{
    uint8_t temperature;
    uint8_t humidity;
    uint16_t light;
    uint8_t dht_valid;
    uint8_t light_valid;
} EnvironmentReading;

uint8_t AppOneNet_Command(char *command, uint32_t timeout_ms);
uint8_t AppOneNet_Subscribe(void);
uint8_t AppOneNet_Publish(const EnvironmentReading *reading);
void AppOneNet_Service(void);

#endif
