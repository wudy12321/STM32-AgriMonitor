#ifndef __LED_H
#define __LED_H

#include "./SYSTEM/sys/sys.h"

extern uint8_t led_state;

void LED_Init(void);
void LED_On(void);
void LED_Off(void);
void LED_Toggle(void);

#endif
