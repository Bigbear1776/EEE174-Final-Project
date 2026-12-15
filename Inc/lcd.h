/*
 * lcd.h
 *
 * Public interface for the application-level LCD library.
 *
 * This file contains the LCD dimensions and the function
 * declarations that other files, such as main.c, can use.
 *
 * The actual function code is located in lcd.c.
 *
 * This header acts like a menu for the LCD library:
 * it tells the rest of the program what the library can do
 * without exposing all of the communication details.
 */


/*
 * Header guard.
 *
 * This prevents the contents of lcd.h from being included
 * multiple times during compilation.
 */
#ifndef LCD_H
#define LCD_H


/*
 * This section allows the header to work with both C and C++.
 *
 * When a C++ file includes this header, extern "C" prevents
 * C++ name mangling so the linker can still find the functions
 * implemented in the C source file.
 */
#ifdef __cplusplus
extern "C" {
#endif


/*
 * Include the STM32 HAL library.
 *
 * This provides:
 * - HAL_StatusTypeDef
 * - uint8_t
 * - STM32 HAL definitions
 *
 * HAL_StatusTypeDef allows each LCD function to report whether
 * the operation succeeded or failed.
 */
#include "stm32f3xx_hal.h"


/*
 * LCD display dimensions.
 *
 * The LCD used by this project has:
 * - 16 character positions across each line.
 * - 2 lines of text.
 *
 * These definitions are used by the library when checking cursor
 * positions and creating complete display lines.
 */
#define LCD_COLS 16U
#define LCD_ROWS 2U


/*
 * Initializes the LCD.
 *
 * The address should be entered as the normal 7-bit I2C address.
 * For example:
 *
 * LCD_Init(0x27);
 *
 * The implementation shifts the address into the format required
 * by the STM32 HAL I2C functions.
 *
 * Returns:
 * HAL_OK if the LCD initializes successfully.
 * HAL_ERROR if the address or configuration is invalid.
 * HAL_BUSY if the I2C peripheral is already being used.
 * HAL_TIMEOUT if the LCD does not respond in time.
 */
HAL_StatusTypeDef LCD_Init(uint8_t address);


/*
 * Sends a command instruction to the LCD.
 *
 * Commands control the behavior of the LCD rather than displaying
 * normal characters.
 *
 * Examples:
 * - Clear the display.
 * - Move the cursor.
 * - Turn the display on or off.
 * - Select the cursor movement direction.
 *
 * cmd:
 * The command byte sent to the LCD.
 */
HAL_StatusTypeDef LCD_SendCommand(uint8_t cmd);


/*
 * Sends one character to the LCD.
 *
 * The LCD places the character at the current cursor position.
 * After the character is written, the cursor normally advances
 * to the next position.
 *
 * data:
 * The character or data byte to display.
 */
HAL_StatusTypeDef LCD_SendData(uint8_t data);


/*
 * Clears the entire LCD display.
 *
 * This removes all visible characters and returns the cursor
 * to the upper-left position.
 */
HAL_StatusTypeDef LCD_Clear(void);


/*
 * Moves the LCD cursor to a selected row and column.
 *
 * The row and column numbers begin at zero:
 *
 * Row 0, Column 0 = upper-left corner.
 * Row 1, Column 0 = beginning of the second line.
 *
 * On a 16x2 LCD:
 * - Valid rows are 0 and 1.
 * - Valid columns are 0 through 15.
 *
 * row:
 * The LCD row number.
 *
 * col:
 * The LCD column number.
 */
HAL_StatusTypeDef LCD_SetCursor(
    uint8_t row,
    uint8_t col
);


/*
 * Sends a null-terminated string to the LCD.
 *
 * A null-terminated string is a normal C string that ends
 * with the special character '\0'. The library sends each
 * character one at a time until it reaches that terminator.
 *
 * Example:
 *
 * LCD_SendString("Temperature:");
 *
 * str:
 * Pointer to the text string that will be displayed.
 */
HAL_StatusTypeDef LCD_SendString(
    const char *str
);


/*
 * Displays a complete line of text.
 *
 * This function moves to the selected row, prints the text,
 * and fills any unused positions with spaces.
 *
 * Filling the unused positions is important because it removes
 * leftover characters from an older, longer message.
 *
 * For example, printing:
 *
 * "Hello"
 *
 * after:
 *
 * "Temperature"
 *
 * will not leave old letters at the end of the line.
 *
 * row:
 * The row where the text should be displayed.
 *
 * str:
 * Pointer to the text string.
 */
HAL_StatusTypeDef LCD_PrintLine(
    uint8_t row,
    const char *str
);


/*
 * End the C and C++ compatibility section.
 */
#ifdef __cplusplus
}
#endif


/*
 * End of the header guard.
 */
#endif /* LCD_H */
