/*
 * stm32_lcd_i2c.c
 *
 * This file contains the lower-level LCD driver.
 *
 * The STM32 does not connect directly to every LCD control pin.
 * Instead, it communicates with a PCF8574 I2C backpack. The backpack
 * converts the I2C messages into the individual signals required by
 * the HD44780 LCD controller.
 *
 * The LCD is operated in 4-bit mode, meaning each 8-bit command or
 * character is split into two separate 4-bit transmissions.
 *
 * Adapted for:
 * Cold Plunge Controller
 * STM32F303K8
 */

#include "stm32_lcd_i2c.h"


/*
 * PCF8574 output-bit assignments.
 *
 * The PCF8574 has eight output pins. Each bit below represents one
 * signal connected from the I2C backpack to the LCD.
 *
 * LCD_RS:
 * Selects whether the LCD receives a command or displayed data.
 *
 * LCD_RW:
 * Selects reading or writing. This driver only writes, so this bit
 * is defined for reference but is not actively used.
 *
 * LCD_ENABLE:
 * The LCD reads the data when this signal is pulsed high and low.
 *
 * LCD_BACKLIGHT:
 * Controls the LCD backlight.
 */
#define LCD_RS         0x01U
#define LCD_RW         0x02U
#define LCD_ENABLE     0x04U
#define LCD_BACKLIGHT  0x08U


/*
 * Maximum time allowed for one I2C transmission.
 *
 * If the LCD backpack does not respond within this time,
 * the STM32 HAL function reports a timeout error.
 */
#define LCD_I2C_TIMEOUT 100U


/*
 * Sends one 4-bit value to the LCD.
 *
 * The LCD reads data during the enable pulse. Therefore, the driver:
 *
 * 1. Places the data and control bits on the backpack.
 * 2. Raises the enable signal.
 * 3. Lowers the enable signal.
 *
 * This three-step sequence acts like pressing a very fast button
 * to tell the LCD, "Read the data that is currently available."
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
     * A NULL pointer means there is no valid LCD structure to use.
     * Returning here prevents the microcontroller from accessing
     * invalid memory.
     */
    if (lcd == NULL)
    {
        return;
    }


    /*
     * If an earlier I2C operation failed, do not continue sending
     * additional data. This keeps one communication error from
     * producing a chain of unpredictable LCD commands.
     */
    if (lcd->last_status != HAL_OK)
    {
        return;
    }


    /*
     * Build the byte that will be sent to the PCF8574.
     *
     * The LCD data uses the upper four bits. The lower bits contain
     * the register-select and backlight controls.
     *
     * The RS bit is especially important:
     * - RS = 0 means the byte is an LCD instruction.
     * - RS = 1 means the byte is a character to display.
     */
    uint8_t data = (nibble & 0xF0U)
                 | (mode ? LCD_RS : 0U)
                 | (lcd->backlight ? LCD_BACKLIGHT : 0U);


    /*
     * These three bytes create the enable pulse:
     *
     * tx[0]: Data is placed on the LCD inputs.
     * tx[1]: Enable goes high, telling the LCD to read the data.
     * tx[2]: Enable goes low, completing the pulse.
     */
    uint8_t tx[3];

    tx[0] = data;
    tx[1] = data | LCD_ENABLE;
    tx[2] = data;


    /*
     * Send the complete enable-pulse sequence to the I2C backpack.
     *
     * The HAL result is saved in last_status so the rest of the
     * library can determine whether the transmission worked.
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
 * Sends one complete 8-bit LCD value.
 *
 * Even though commands and characters are eight bits, the LCD is
 * configured for 4-bit operation. The byte must therefore be sent
 * in two pieces:
 *
 * First:  upper four bits.
 * Second: lower four bits shifted into the upper position.
 */
static void LCD_SendByte(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t value,
    uint8_t mode)
{
    /*
     * Send the upper half of the byte first.
     */
    LCD_WriteNibble(lcd, value & 0xF0U, mode);


    /*
     * Move the lower four bits into the upper four-bit position.
     *
     * For example:
     * 0x41 becomes:
     * - Upper nibble: 0x40
     * - Lower nibble shifted left: 0x10
     */
    LCD_WriteNibble(lcd, (uint8_t)(value << 4), mode);
}


/*
 * Sends an instruction to the LCD.
 *
 * Commands change the LCD's behavior. For example:
 *
 * 0x01 = Clear the display.
 * 0x02 = Return the cursor home.
 * 0x06 = Move the cursor right after each character.
 * 0x0C = Turn the display on and the cursor off.
 * 0x28 = Select 4-bit, two-line operation.
 */
void LCD_I2C_Command(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t cmd)
{
    /*
     * Send the command with RS set to zero.
     * This tells the LCD that the byte is an instruction,
     * not a character to display.
     */
    LCD_SendByte(lcd, cmd, 0U);


    /*
     * Clearing the display and returning home take longer than
     * normal commands because the LCD must internally erase or
     * reposition its display memory.
     */
    if (cmd == 0x01U || cmd == 0x02U)
    {
        HAL_Delay(2U);
    }
}


/*
 * Writes one character to the LCD.
 *
 * Character data is sent with RS set to one. The LCD interprets
 * the byte as a character and places it at the current cursor
 * position.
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
 * Writes a complete C string to the LCD.
 *
 * C strings end with a special null character, '\0'. The function
 * continues sending characters until it reaches that terminator
 * or an I2C error occurs.
 */
void LCD_I2C_Print(
    LCD_I2C_HandleTypeDef *lcd,
    const char *str)
{
    /*
     * Check both pointers before using them.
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
     * Send one character at a time.
     *
     * The LCD cursor automatically moves to the next position
     * after each character because the entry-mode command enabled
     * automatic cursor incrementing.
     */
    while (*str != '\0' && lcd->last_status == HAL_OK)
    {
        LCD_I2C_WriteChar(lcd, *str);
        str++;
    }
}


/*
 * Clears the entire LCD display.
 *
 * The LCD's clear command is 0x01. The lower-level command function
 * also supplies the extra delay required by this command.
 */
void LCD_I2C_Clear(
    LCD_I2C_HandleTypeDef *lcd)
{
    LCD_I2C_Command(lcd, 0x01U);
}


/*
 * Moves the LCD cursor to a selected row and column.
 *
 * The LCD does not use a simple row-and-column coordinate system
 * internally. Instead, each character position has a DDRAM address.
 * These row offsets convert a readable row number into the correct
 * internal LCD memory address.
 */
void LCD_I2C_SetCursor(
    LCD_I2C_HandleTypeDef *lcd,
    uint8_t row,
    uint8_t col)
{
    /*
     * Starting DDRAM address for each possible LCD row.
     *
     * For a normal 16x2 display:
     * - Row 0 begins at address 0x00.
     * - Row 1 begins at address 0x40.
     */
    static const uint8_t row_offsets[] =
    {
        0x00U,
        0x40U,
        0x14U,
        0x54U
    };


    /*
     * Make sure a valid LCD structure was provided.
     */
    if (lcd == NULL)
    {
        return;
    }


    /*
     * Reject positions outside the supported range.
     *
     * These limits allow the driver to support displays up to
     * four rows and twenty columns. The application adapter
     * limits the position to the actual 16x2 display.
     */
    if (row >= 4U || col >= 20U)
    {
        lcd->last_status = HAL_ERROR;
        return;
    }


    /*
     * The command 0x80 tells the LCD that the following value is
     * a DDRAM cursor address.
     *
     * Adding the row offset and column produces the exact location
     * where the next character will be written.
     */
    LCD_I2C_Command(
        lcd,
        (uint8_t)(0x80U + row_offsets[row] + col)
    );
}


/*
 * Initializes the LCD and places it into 4-bit mode.
 *
 * When power is first applied, the LCD may not know whether it
 * should communicate using 8 bits or 4 bits. The startup sequence
 * begins by sending special nibbles that force the LCD into a
 * known state before normal commands are used.
 */
void LCD_I2C_Init(
    LCD_I2C_HandleTypeDef *lcd)
{
    /*
     * Do not continue if the handle does not point to a valid
     * LCD configuration.
     */
    if (lcd == NULL)
    {
        return;
    }


    /*
     * Reset the status before beginning initialization.
     *
     * This is important because LCD_WriteNibble() refuses to send
     * anything if last_status contains an old error.
     */
    lcd->last_status = HAL_OK;


    /*
     * Give the LCD time to finish its power-on reset.
     */
    HAL_Delay(50U);


    /*
     * Send the first part of the HD44780 startup sequence.
     *
     * These are sent as individual nibbles because the LCD has
     * not entered 4-bit mode yet.
     */
    LCD_WriteNibble(lcd, 0x30U, 0U);
    HAL_Delay(5U);

    LCD_WriteNibble(lcd, 0x30U, 0U);
    HAL_Delay(1U);

    LCD_WriteNibble(lcd, 0x30U, 0U);
    HAL_Delay(1U);


    /*
     * This nibble instructs the LCD to begin using 4-bit mode.
     * From this point forward, complete bytes can be sent as two
     * separate nibbles.
     */
    LCD_WriteNibble(lcd, 0x20U, 0U);
    HAL_Delay(1U);


    /*
     * Function set:
     * - 4-bit communication.
     * - Two display lines.
     * - 5x8 character font.
     */
    LCD_I2C_Command(lcd, 0x28U);


    /*
     * Turn the display off temporarily while the remaining setup
     * commands are sent.
     */
    LCD_I2C_Command(lcd, 0x08U);


    /*
     * Remove any old characters and return the cursor home.
     */
    LCD_I2C_Clear(lcd);


    /*
     * Configure entry mode so the cursor moves one position to
     * the right after each character is displayed.
     */
    LCD_I2C_Command(lcd, 0x06U);


    /*
     * Turn the display on and leave the cursor invisible.
     */
    LCD_I2C_Command(lcd, 0x0CU);
}
