/*
 * stm32_lcd_i2c.c
 *
 * This file contains the implementation of the LCD I2C library.
 *
 * The library communicates with an HD44780-compatible LCD through
 * a PCF8574 I2C backpack using the STM32 HAL library.
 *
 * Adapted for:
 * Cold Plunge Controller
 * STM32F303K8
 */


/* Include the LCD library header file. */
#include "stm32_lcd_i2c.h"


/*
 * PCF8574 control-bit definitions.
 *
 * These bits control the signals sent from the I2C backpack
 * to the LCD.
 */
#define LCD_RS         0x01U  /* Register Select: 0 = command, 1 = data */
#define LCD_RW         0x02U  /* Read/write control bit */
#define LCD_ENABLE     0x04U  /* Enable pulse control bit */
#define LCD_BACKLIGHT  0x08U  /* LCD backlight control bit */


/*
 * Maximum amount of time to wait for an I2C transmission.
 *
 * The value is measured in milliseconds.
 */
#define LCD_I2C_TIMEOUT 100U


/*
 * Sends one 4-bit nibble to the LCD.
 *
 * The LCD receives data by using an enable pulse:
 *
 * 1. Place the data on the I2C output.
 * 2. Set the enable bit.
 * 3. Clear the enable bit.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * nibble:
 * The upper four bits containing the LCD data.
 *
 * mode:
 * 0 = command mode.
 * 1 = character-data mode.
 */
static void LCD_WriteNibble(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t nibble,
    uint8_t mode)
{
    /*
     * Stop immediately if the LCD handle is invalid.
     */
    if (lcd == NULL)
    {
        return;
    }


    /*
     * Stop sending data if a previous LCD operation failed.
     *
     * The last_status value must be initialized to HAL_OK
     * before the LCD is used.
     */
    if (lcd->last_status != HAL_OK)
    {
        return;
    }


    /*
     * Construct the byte sent to the PCF8574.
     *
     * The LCD data occupies the upper four bits.
     * The lower bits control RS and the backlight.
     */
    uint8_t data = (nibble & 0xF0U)
                 | (mode ? LCD_RS : 0U)
                 | (lcd->backlight ? LCD_BACKLIGHT : 0U);


    /*
     * The three transmitted bytes create the LCD enable pulse.
     */
    uint8_t tx[3];

    tx[0] = data;
    tx[1] = data | LCD_ENABLE;
    tx[2] = data;


    /*
     * Send the enable-pulse sequence to the LCD backpack.
     *
     * The result is saved so later functions can determine
     * whether the transmission succeeded.
     */
    lcd->last_status = HAL_I2C_Master_Transmit(
        lcd->hi2c,
        lcd->i2c_addr,
        tx,
        sizeof(tx),
        LCD_I2C_TIMEOUT
    );
}


/*
 * Sends one complete 8-bit command or character to the LCD.
 *
 * Because the LCD is operating in 4-bit mode, the byte is split
 * into two separate nibbles:
 *
 * 1. Upper nibble.
 * 2. Lower nibble.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * value:
 * Command or character byte.
 *
 * mode:
 * 0 = command mode.
 * 1 = character-data mode.
 */
static void LCD_SendByte(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t value,
    uint8_t mode)
{
    /*
     * Send the upper four bits first.
     */
    LCD_WriteNibble(lcd, value & 0xF0U, mode);


    /*
     * Shift the lower four bits into the upper position
     * before sending them to the LCD.
     */
    LCD_WriteNibble(lcd, (uint8_t)(value << 4), mode);
}


/*
 * Sends a command instruction to the LCD.
 *
 * Examples:
 * 0x01 = Clear display.
 * 0x02 = Return cursor home.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * cmd:
 * LCD command byte.
 */
void LCD_I2C_Command(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t cmd)
{
    /*
     * Send the command in command mode.
     */
    LCD_SendByte(lcd, cmd, 0U);


    /*
     * Clear-display and return-home commands require
     * additional processing time inside the LCD.
     */
    if (cmd == 0x01U || cmd == 0x02U)
    {
        HAL_Delay(2U);
    }
}


/*
 * Writes one character to the LCD.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * data:
 * Character to display.
 */
void LCD_I2C_WriteChar(
    LCD_I2C_HandleTypeDef *lcd,
    char data)
{
    /*
     * Send the character in data mode.
     */
    LCD_SendByte(lcd, (uint8_t)data, 1U);
}


/*
 * Writes a null-terminated string to the LCD.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 *
 * str:
 * Pointer to the string that will be displayed.
 */
void LCD_I2C_Print(
    LCD_I2C_HandleTypeDef *lcd,
    const char *str)
{
    /*
     * Check whether the LCD handle or string pointer is invalid.
     */
    if (lcd == NULL || str == NULL)
    {
        if (lcd != NULL)
        {
            lcd->last_status = HAL_ERROR;
        }

        return;
    }


    /*
     * Send each character until the null terminator is reached.
     *
     * Stop if an I2C error occurs.
     */
    while (*str != '\0' && lcd->last_status == HAL_OK)
    {
        LCD_I2C_WriteChar(lcd, *str);
        str++;
    }
}


/*
 * Clears all text from the LCD display.
 */
void LCD_I2C_Clear(
    LCD_I2C_HandleTypeDef *lcd)
{
    /*
     * The clear-display command is 0x01.
     */
    LCD_I2C_Command(lcd, 0x01U);
}


/*
 * Moves the LCD cursor to a specified row and column.
 *
 * Row and column numbering begin at zero.
 *
 * For a 16x2 LCD:
 * - Row 0 contains the top line.
 * - Row 1 contains the bottom line.
 * - Columns range from 0 through 15.
 */
void LCD_I2C_SetCursor(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t row,
    uint8_t col)
{
    /*
     * Starting DDRAM addresses for common LCD rows.
     *
     * These values allow the same function to support
     * different LCD sizes.
     */
    static const uint8_t row_offsets[] =
    {
        0x00U,  /* Row 0 */
        0x40U,  /* Row 1 */
        0x14U,  /* Row 2 */
        0x54U   /* Row 3 */
    };


    /*
     * Check that the LCD handle is valid.
     */
    if (lcd == NULL)
    {
        return;
    }


    /*
     * Check that the selected row and column are valid.
     *
     * The current limits support displays up to 4 rows
     * and 20 columns.
     */
    if (row >= 4U || col >= 20U)
    {
        lcd->last_status = HAL_ERROR;
        return;
    }


    /*
     * Set the DDRAM address.
     *
     * The 0x80 command tells the LCD that the following
     * value is a cursor-position address.
     */
    LCD_I2C_Command(
        lcd,
        (uint8_t)(0x80U + row_offsets[row] + col)
    );
}


/*
 * Initializes the LCD in 4-bit mode.
 *
 * This function performs the required HD44780 startup sequence.
 *
 * lcd:
 * Pointer to the LCD handle structure.
 */
void LCD_I2C_Init(
    LCD_I2C_HandleTypeDef *lcd)
{
    /*
     * Stop if the LCD handle is invalid.
     */
    if (lcd == NULL)
    {
        return;
    }


    /*
     * Make sure the first initialization attempt can run.
     */
    lcd->last_status = HAL_OK;


    /*
     * Wait for the LCD to finish powering on.
     */
    HAL_Delay(50U);


    /*
     * Send the HD44780 initialization sequence.
     *
     * These commands are sent as nibbles because
     * the LCD has not entered 4-bit mode yet.
     */
    LCD_WriteNibble(lcd, 0x30U, 0U);
    HAL_Delay(5U);

    LCD_WriteNibble(lcd, 0x30U, 0U);
    HAL_Delay(1U);

    LCD_WriteNibble(lcd, 0x30U, 0U);
    HAL_Delay(1U);


    /*
     * Tell the LCD to enter 4-bit communication mode.
     */
    LCD_WriteNibble(lcd, 0x20U, 0U);
    HAL_Delay(1U);


    /*
     * Configure the LCD for:
     * - 4-bit operation.
     * - Two display lines.
     * - 5x8 character font.
     */
    LCD_I2C_Command(lcd, 0x28U);


    /*
     * Turn the display off while completing setup.
     */
    LCD_I2C_Command(lcd, 0x08U);


    /*
     * Clear any existing characters from the display.
     */
    LCD_I2C_Clear(lcd);


    /*
     * Configure the cursor to move from left to right
     * after each character is written.
     */
    LCD_I2C_Command(lcd, 0x06U);


    /*
     * Turn the display on.
     *
     * The cursor is disabled.
     */
    LCD_I2C_Command(lcd, 0x0CU);
}
