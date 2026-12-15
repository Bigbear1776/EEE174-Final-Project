/*
 * lcd.c
 *
 * Application-level adapter for the STM32 I2C LCD library.
 *
 * This file provides simple LCD functions such as:
 * - LCD_Init()
 * - LCD_Clear()
 * - LCD_SetCursor()
 * - LCD_SendString()
 *
 * These functions use the lower-level functions defined in:
 * - stm32_lcd_i2c.h
 * - stm32_lcd_i2c.c
 */


/* Include the simple application-level LCD function declarations. */
#include "lcd.h"


/* Include the I2C1 peripheral handle declaration. */
#include "i2c.h"


/* Include the lower-level LCD I2C library. */
#include "stm32_lcd_i2c.h"


/* Include NULL and standard definitions. */
#include <stddef.h>


/*
 * Private LCD handle.
 *
 * This structure stores the I2C peripheral, LCD address,
 * backlight state, and status of the most recent operation.
 */
static LCD_I2C_HandleTypeDef display;


/*
 * Tracks whether the LCD has been successfully initialized.
 *
 * 0 = LCD is not initialized.
 * 1 = LCD is initialized and ready to use.
 */
static uint8_t initialized = 0U;


/*
 * Initializes the LCD.
 *
 * address:
 * The unshifted 7-bit I2C address of the LCD backpack.
 *
 * Example:
 * LCD_Init(0x27);
 *
 * The address is shifted left by one bit because that is
 * the format required by STM32 HAL I2C functions.
 */
HAL_StatusTypeDef LCD_Init(uint8_t address)
{
    /*
     * Mark the LCD as unavailable while initialization
     * is taking place.
     */
    initialized = 0U;


    /*
     * A standard 7-bit I2C address must be between 0x00
     * and 0x7F.
     */
    if (address > 0x7FU)
    {
        return HAL_ERROR;
    }


    /*
     * Connect the LCD library to the STM32 I2C1 peripheral.
     */
    display.hi2c = &hi2c1;


    /*
     * Convert the 7-bit address into the shifted address
     * format expected by HAL_I2C_Master_Transmit().
     */
    display.i2c_addr = (uint8_t)(address << 1);


    /*
     * Turn on the LCD backlight.
     */
    display.backlight = 1U;


    /*
     * Clear any previous error status before initialization.
     */
    display.last_status = HAL_OK;


    /*
     * Check whether an LCD is responding at the selected
     * I2C address.
     *
     * The value 2 means the HAL will attempt communication
     * two times before reporting a failure.
     */
    display.last_status = HAL_I2C_IsDeviceReady(
        display.hi2c,
        display.i2c_addr,
        2U,
        100U
    );


    /*
     * Stop if the LCD did not respond.
     */
    if (display.last_status != HAL_OK)
    {
        return display.last_status;
    }


    /*
     * Run the HD44780 LCD initialization sequence.
     */
    LCD_I2C_Init(&display);


    /*
     * Mark the LCD as ready only if initialization succeeded.
     */
    initialized = (display.last_status == HAL_OK) ? 1U : 0U;


    /*
     * Return the result of the initialization process.
     */
    return display.last_status;
}


/*
 * Sends a command instruction to the LCD.
 *
 * cmd:
 * LCD command byte.
 */
HAL_StatusTypeDef LCD_SendCommand(uint8_t cmd)
{
    /*
     * Do not send commands until initialization succeeds.
     */
    if (initialized == 0U)
    {
        return HAL_ERROR;
    }


    /*
     * Send the command through the lower-level LCD library.
     *
     * The lower-level function also handles the additional
     * delay required by clear-display and return-home commands.
     */
    LCD_I2C_Command(&display, cmd);


    /*
     * Return the result of the I2C operation.
     */
    return display.last_status;
}


/*
 * Sends one character of data to the LCD.
 *
 * data:
 * Character data to display.
 */
HAL_StatusTypeDef LCD_SendData(uint8_t data)
{
    /*
     * Do not send data until initialization succeeds.
     */
    if (initialized == 0U)
    {
        return HAL_ERROR;
    }


    /*
     * Write the character through the lower-level LCD library.
     */
    LCD_I2C_WriteChar(&display, (char)data);


    /*
     * Return the result of the operation.
     */
    return display.last_status;
}


/*
 * Clears the LCD display and returns the cursor
 * to the home position.
 */
HAL_StatusTypeDef LCD_Clear(void)
{
    /*
     * The LCD clear-display command is 0x01.
     */
    return LCD_SendCommand(0x01U);
}


/*
 * Places the cursor at a selected row and column.
 *
 * row:
 * LCD row number, beginning at 0.
 *
 * col:
 * LCD column number, beginning at 0.
 */
HAL_StatusTypeDef LCD_SetCursor(
    uint8_t row,
    uint8_t col)
{
    /*
     * Make sure the LCD has been initialized and that
     * the requested position is within the display limits.
     */
    if (initialized == 0U ||
        row >= LCD_ROWS ||
        col >= LCD_COLS)
    {
        return HAL_ERROR;
    }


    /*
     * Move the cursor through the lower-level LCD library.
     */
    LCD_I2C_SetCursor(&display, row, col);


    /*
     * Return the result of the operation.
     */
    return display.last_status;
}


/*
 * Sends a null-terminated string to the LCD.
 *
 * str:
 * Pointer to the text string.
 */
HAL_StatusTypeDef LCD_SendString(const char *str)
{
    /*
     * Check that the LCD is initialized and that
     * the string pointer is valid.
     */
    if (initialized == 0U || str == NULL)
    {
        return HAL_ERROR;
    }


    /*
     * Send the complete string through the lower-level
     * LCD library.
     */
    LCD_I2C_Print(&display, str);


    /*
     * Return the result of the operation.
     */
    return display.last_status;
}


/*
 * Prints a complete line on the LCD.
 *
 * The line is padded with spaces so old characters
 * are removed when a shorter message replaces a longer one.
 *
 * row:
 * LCD row number.
 *
 * str:
 * Text to display.
 */
HAL_StatusTypeDef LCD_PrintLine(
    uint8_t row,
    const char *str)
{
    /*
     * Create a temporary string with room for:
     * - LCD_COLS characters.
     * - One null terminator.
     */
    char line[LCD_COLS + 1U];


    /*
     * Track the current position in the temporary string.
     */
    uint8_t i = 0U;


    /*
     * Check that the input string and row are valid.
     */
    if (str == NULL || row >= LCD_ROWS)
    {
        return HAL_ERROR;
    }


    /*
     * Copy characters into the line buffer until:
     * - The LCD line is full.
     * - The end of the input string is reached.
     */
    while (i < LCD_COLS && *str != '\0')
    {
        line[i] = *str;
        i++;
        str++;
    }


    /*
     * Fill the remaining positions with spaces.
     *
     * This prevents leftover characters from a previous
     * longer message from remaining on the LCD.
     */
    while (i < LCD_COLS)
    {
        line[i] = ' ';
        i++;
    }


    /*
     * Add the null terminator required for a C string.
     */
    line[i] = '\0';


    /*
     * Move the cursor to the beginning of the selected row.
     */
    HAL_StatusTypeDef status = LCD_SetCursor(row, 0U);


    /*
     * Stop if moving the cursor failed.
     */
    if (status != HAL_OK)
    {
        return status;
    }


    /*
     * Send the completed and padded line to the LCD.
     */
    return LCD_SendString(line);
}
