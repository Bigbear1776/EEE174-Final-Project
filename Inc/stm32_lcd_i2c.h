/*
 * stm32_lcd_i2c.h
 *
 * This file contains the definitions and function prototypes
 * for controlling an HD44780-compatible LCD through an I2C
 * backpack using the STM32 HAL library.
 *
 * Adapted for:
 * Cold Plunge Controller
 * STM32F303K8
 */


/*
 * Header guard.
 *
 * This prevents the contents of this file from being included
 * more than once during compilation.
 */
#ifndef INC_STM32_LCD_I2C_H_
#define INC_STM32_LCD_I2C_H_


/*
 * Include the STM32 HAL library.
 *
 * This provides:
 * - I2C_HandleTypeDef
 * - HAL_StatusTypeDef
 * - uint8_t
 * - STM32 peripheral definitions
 */
#include "stm32f3xx_hal.h"


/*
 * LCD_I2C_HandleTypeDef
 *
 * This structure stores all information needed to control
 * one LCD display connected through I2C.
 */
typedef struct
{
    /*
     * Pointer to the STM32 I2C peripheral being used.
     *
     * Example:
     * &hi2c1
     */
    I2C_HandleTypeDef *hi2c;


    /*
     * I2C address of the LCD backpack.
     *
     * This address is normally shifted left by one bit
     * when used with the STM32 HAL functions.
     *
     * Example:
     * 0x27 << 1
     */
    uint8_t i2c_addr;


    /*
     * Stores the LCD backlight state.
     *
     * A value of 1 turns the backlight on.
     * A value of 0 turns the backlight off.
     */
    uint8_t backlight;


    /*
     * Stores the result of the most recent LCD operation.
     *
     * This can be checked for values such as:
     * - HAL_OK
     * - HAL_ERROR
     * - HAL_BUSY
     * - HAL_TIMEOUT
     */
    HAL_StatusTypeDef last_status;

} LCD_I2C_HandleTypeDef;


/*
 * Public LCD library functions
 *
 * These functions are available to other source files,
 * such as main.c.
 */


/*
 * Initializes the LCD.
 *
 * This function:
 * - Configures the LCD for 4-bit operation.
 * - Sets the display mode.
 * - Enables the display.
 * - Clears the screen.
 * - Sets the cursor to the home position.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 */
void LCD_I2C_Init(LCD_I2C_HandleTypeDef *lcd);


/*
 * Sends a command instruction to the LCD.
 *
 * Examples of LCD commands include:
 * - Clear display
 * - Return home
 * - Set cursor position
 * - Turn display on or off
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * cmd:
 * Command byte sent to the LCD.
 */
void LCD_I2C_Command(LCD_I2C_HandleTypeDef *lcd,
                     uint8_t cmd);


/*
 * Writes one character to the LCD.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * data:
 * Character that will be displayed.
 */
void LCD_I2C_WriteChar(LCD_I2C_HandleTypeDef *lcd,
                       char data);


/*
 * Writes a null-terminated text string to the LCD.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * str:
 * Pointer to the text string.
 */
void LCD_I2C_Print(LCD_I2C_HandleTypeDef *lcd,
                   const char *str);


/*
 * Clears the LCD display.
 *
 * After clearing the display, the cursor is normally
 * returned to the home position.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 */
void LCD_I2C_Clear(LCD_I2C_HandleTypeDef *lcd);


/*
 * Moves the LCD cursor to a specific row and column.
 *
 * Row and column numbering normally begin at zero.
 *
 * For a 16x2 LCD:
 * - Row 0, Column 0 is the upper-left corner.
 * - Row 1, Column 0 is the lower-left corner.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * row:
 * LCD row number.
 *
 * col:
 * LCD column number.
 */
void LCD_I2C_SetCursor(LCD_I2C_HandleTypeDef *lcd,
                       uint8_t row,
                       uint8_t col);


/*
 * End of the header guard.
 */
#endif /* INC_STM32_LCD_I2C_H_ */
