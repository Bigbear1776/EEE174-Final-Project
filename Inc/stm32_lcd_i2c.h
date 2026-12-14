
/*
 * stm32_lcd_i2c.h
 *
 * Based on Fogyvishnu/stm32_lcd_i2c
 * Copyright (c) 2025 M. Vishnu Prashanth
 * MIT License
 *
 * Adapted for Cold Plunge Controller
 * STM32F303K8
 */

#ifndef INC_STM32_LCD_I2C_H_
#define INC_STM32_LCD_I2C_H_

#include "stm32f3xx_hal.h"

/* LCD handle structure */

typedef struct
{
    I2C_HandleTypeDef *hi2c;
    uint8_t i2c_addr;
    uint8_t backlight;
    HAL_StatusTypeDef last_status;

} LCD_I2C_HandleTypeDef;


/* Public functions */

void LCD_I2C_Init(LCD_I2C_HandleTypeDef *lcd);

void LCD_I2C_Command(LCD_I2C_HandleTypeDef *lcd,
                     uint8_t cmd);

void LCD_I2C_WriteChar(LCD_I2C_HandleTypeDef *lcd,
                       char data);

void LCD_I2C_Print(LCD_I2C_HandleTypeDef *lcd,
                   const char *str);

void LCD_I2C_Clear(LCD_I2C_HandleTypeDef *lcd);

void LCD_I2C_SetCursor(LCD_I2C_HandleTypeDef *lcd,
                       uint8_t row,
                       uint8_t col);

#endif
