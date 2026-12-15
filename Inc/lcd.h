#ifndef LCD_H
#define LCD_H
/*
 * LCD.h
 *
 * This header file contains the public definitions and function
 * declarations for controlling a 16x2 LCD screen.
 *
 * The actual function code will be placed in LCD.c.
 */
/* Include the STM32 HAL library for HAL_StatusTypeDef and STM32 types. */
#include "stm32f3xx_hal.h"
/*
 * LCD display dimensions.
 *
 * LCD_COLS represents the number of character columns.
 * LCD_ROWS represents the number of character rows.
 */

#define LCD_COLS 16
#define LCD_ROWS 2
/*
 * Initializes the LCD.
 *
 * address:
 * The I2C address of the LCD backpack.
 *
 * Returns:
 * HAL_OK if initialization is successful.
 * Another HAL status value if an error occurs.
 */

HAL_StatusTypeDef LCD_Init(uint8_t address);
/*
 * Sends a command instruction to the LCD.
 *
 * cmd:
 * The command byte that controls the LCD.
 */
HAL_StatusTypeDef LCD_SendCommand(uint8_t cmd);
/*
 * Sends one character of data to the LCD.
 *
 * data:
 * The character or data byte to display.
 */
HAL_StatusTypeDef LCD_SendData(uint8_t data);
/*
 * Clears all text from the LCD screen and returns
 * the cursor to the home position.
 */
HAL_StatusTypeDef LCD_Clear(void);
/*
 * Moves the LCD cursor to a specified position.
 *
 * row:
 * The row number, beginning at 0.
 *
 * col:
 * The column number, beginning at 0.
 */
HAL_StatusTypeDef LCD_SetCursor(uint8_t row, uint8_t col);
/*
 * Sends a complete string of text to the LCD.
 *
 * str:
 * A pointer to the string that will be displayed.
 */
HAL_StatusTypeDef LCD_SendString(const char *str);
/*
 * Displays a string on a selected row.
 *
 * row:
 * The row where the text will be displayed.
 *
 * str:
 * A pointer to the text string.
 */
HAL_StatusTypeDef LCD_PrintLine(uint8_t row, const char *str);

#endif
