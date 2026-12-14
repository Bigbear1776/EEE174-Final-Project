#ifndef LCD_H
#define LCD_H

#include "stm32f3xx_hal.h"

#define LCD_COLS 16
#define LCD_ROWS 2

HAL_StatusTypeDef LCD_Init(uint8_t address);
HAL_StatusTypeDef LCD_SendCommand(uint8_t cmd);
HAL_StatusTypeDef LCD_SendData(uint8_t data);
HAL_StatusTypeDef LCD_Clear(void);
HAL_StatusTypeDef LCD_SetCursor(uint8_t row, uint8_t col);
HAL_StatusTypeDef LCD_SendString(const char *str);
HAL_StatusTypeDef LCD_PrintLine(uint8_t row, const char *str);

#endif
