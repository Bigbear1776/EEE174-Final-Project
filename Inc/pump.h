
#ifndef PUMP_H
#define PUMP_H

#include "stm32f3xx_hal.h"

void Pump_Init(void);

void Pump_On(void);

void Pump_Off(void);

void Pump_SetState(uint8_t state);

uint8_t Pump_GetState(void);

#endif
