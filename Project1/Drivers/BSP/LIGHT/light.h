#ifndef LIGHT_H
#define LIGHT_H

#include "./SYSTEM/sys/sys.h"

/* AO on PA1, module powered from 3.3 V. Raw readings range from 0 to 4095. */
uint8_t Light_Init(void);
uint8_t Light_ReadRaw(uint16_t *value);

#endif
