
/*
 * stm32_lcd_i2c.c
 *
 * Based on Fogyvishnu/stm32_lcd_i2c
 * Copyright (c) 2025 M. Vishnu Prashanth
 * MIT License
 *
 * Adapted for Cold Plunge Controller
 * STM32F303K8
 */

#include "stm32_lcd_i2c.h"

/* PCF8574 control bits */

#define LCD_RS         0x01
#define LCD_RW         0x02
#define LCD_ENABLE     0x04
#define LCD_BACKLIGHT  0x08

#define LCD_I2C_TIMEOUT 100U


/* Transmit a 4-bit nibble */

static void LCD_WriteNibble(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t nibble,
    uint8_t mode)
{
    if (lcd->last_status != HAL_OK)
    {
        return;
    }

    uint8_t data = (nibble & 0xF0)
                 | (mode ? LCD_RS : 0)
                 | (lcd->backlight ? LCD_BACKLIGHT : 0);

    uint8_t tx[3];

    /* Generate enable pulse */

    tx[0] = data;
    tx[1] = data | LCD_ENABLE;
    tx[2] = data;

    lcd->last_status = HAL_I2C_Master_Transmit(
        lcd->hi2c,
        lcd->i2c_addr,
        tx,
        sizeof(tx),
        LCD_I2C_TIMEOUT
    );
}


/* Transmit a complete 8-bit value */

static void LCD_SendByte(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t value,
    uint8_t mode)
{
    /* Upper nibble */

    LCD_WriteNibble(lcd, value & 0xF0, mode);

    /* Lower nibble */

    LCD_WriteNibble(lcd, (uint8_t)(value << 4), mode);
}


/* Send an LCD command */

void LCD_I2C_Command(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t cmd)
{
    LCD_SendByte(lcd, cmd, 0);

    /* Clear and return-home commands
       require additional execution time */

    if (cmd == 0x01 || cmd == 0x02)
    {
        HAL_Delay(2);
    }
}


/* Write a single character */

void LCD_I2C_WriteChar(
    LCD_I2C_HandleTypeDef *lcd,
    char data)
{
    LCD_SendByte(lcd, (uint8_t)data, 1);
}


/* Print a null-terminated string */

void LCD_I2C_Print(
    LCD_I2C_HandleTypeDef *lcd,
    const char *str)
{
    if (str == NULL)
    {
        lcd->last_status = HAL_ERROR;
        return;
    }

    while (*str && lcd->last_status == HAL_OK)
    {
        LCD_I2C_WriteChar(lcd, *str++);
    }
}


/* Clear LCD display */

void LCD_I2C_Clear(
    LCD_I2C_HandleTypeDef *lcd)
{
    LCD_I2C_Command(lcd, 0x01);
}


/* Set cursor position */

void LCD_I2C_SetCursor(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t row,
    uint8_t col)
{
    static const uint8_t row_offsets[] =
    {
        0x00, 0x40, 0x14, 0x54
    };

    if (row >= 4 || col >= 20)
    {
        lcd->last_status = HAL_ERROR;
        return;
    }

    LCD_I2C_Command(
        lcd,
        (uint8_t)(0x80 | (row_offsets[row] + col))
    );
}


/* Initialize HD44780 LCD in 4-bit mode */

void LCD_I2C_Init(
    LCD_I2C_HandleTypeDef *lcd)
{
    /* LCD power-on delay */

    HAL_Delay(50);

    /* HD44780 initialization sequence */

    LCD_WriteNibble(lcd, 0x30, 0);
    HAL_Delay(5);

    LCD_WriteNibble(lcd, 0x30, 0);
    HAL_Delay(1);

    LCD_WriteNibble(lcd, 0x30, 0);
    HAL_Delay(1);

    /* Enter 4-bit mode */

    LCD_WriteNibble(lcd, 0x20, 0);
    HAL_Delay(1);

    /* 4-bit mode, 2 lines, 5x8 font */

    LCD_I2C_Command(lcd, 0x28);

    /* Display OFF */

    LCD_I2C_Command(lcd, 0x08);

    /* Clear display */

    LCD_I2C_Clear(lcd);

    /* Increment cursor */

    LCD_I2C_Command(lcd, 0x06);

    /* Display ON, cursor OFF */

    LCD_I2C_Command(lcd, 0x0C);
}
