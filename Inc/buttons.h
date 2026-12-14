
#ifndef BUTTONS_H
#define BUTTONS_H

#include "stm32f3xx_hal.h"

#define BUTTON_UP      0x01U
#define BUTTON_DOWN    0x02U
#define BUTTON_START   0x04U

void Buttons_Init(void);

uint8_t Buttons_Update(void);

#endif
