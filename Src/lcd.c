/* Application adapter for Fogyvishnu/stm32_lcd_i2c.
 * Requires the transport changes documented in README.txt.
 */
#include "lcd.h"
#include "i2c.h"
#include "stm32_lcd_i2c.h"
#include <stddef.h>

static LCD_I2C_HandleTypeDef display;
static uint8_t initialized;

HAL_StatusTypeDef LCD_Init(uint8_t address)
{
    initialized = 0;
    if (address > 0x7F) return HAL_ERROR;

    display.hi2c = &hi2c1;
    display.i2c_addr = (uint8_t)(address << 1);
    display.backlight = 1;
    display.last_status = HAL_OK;

    HAL_Delay(50);
    display.last_status = HAL_I2C_IsDeviceReady(
        display.hi2c, display.i2c_addr, 2, 100);
    if (display.last_status != HAL_OK) return display.last_status;

    LCD_I2C_Init(&display);
    initialized = (display.last_status == HAL_OK);
    return display.last_status;
}

HAL_StatusTypeDef LCD_SendCommand(uint8_t cmd)
{
    if (!initialized) return HAL_ERROR;
    LCD_I2C_Command(&display, cmd);
    if (cmd == 0x01 || cmd == 0x02) HAL_Delay(2);
    return display.last_status;
}

HAL_StatusTypeDef LCD_SendData(uint8_t data)
{
    if (!initialized) return HAL_ERROR;
    LCD_I2C_WriteChar(&display, (char)data);
    return display.last_status;
}

HAL_StatusTypeDef LCD_Clear(void)
{
    return LCD_SendCommand(0x01);
}

HAL_StatusTypeDef LCD_SetCursor(uint8_t row, uint8_t col)
{
    if (!initialized || row >= LCD_ROWS || col >= LCD_COLS)
        return HAL_ERROR;
    LCD_I2C_SetCursor(&display, row, col);
    return display.last_status;
}

HAL_StatusTypeDef LCD_SendString(const char *str)
{
    if (!initialized || str == NULL) return HAL_ERROR;
    LCD_I2C_Print(&display, str);
    return display.last_status;
}

HAL_StatusTypeDef LCD_PrintLine(uint8_t row, const char *str)
{
    char line[LCD_COLS + 1];
    uint8_t i = 0;
    if (str == NULL || row >= LCD_ROWS) return HAL_ERROR;

    while (i < LCD_COLS && *str != '\0') line[i++] = *str++;
    while (i < LCD_COLS) line[i++] = ' ';
    line[i] = '\0';

    HAL_StatusTypeDef status = LCD_SetCursor(row, 0);
    if (status != HAL_OK) return status;
    return LCD_SendString(line);
}
