/*
 * buttons.h
 *
 * Public interface for the push-button module.
 *
 * This file defines the button events that can be detected
 * and declares the functions used to initialize and read
 * the buttons.
 *
 * The actual button-processing code belongs in buttons.c.
 */


/*
 * Header guard.
 *
 * Prevents this file from being included more than once
 * during compilation.
 */
#ifndef BUTTONS_H
#define BUTTONS_H


/*
 * Include the STM32 HAL library.
 *
 * This provides the uint8_t data type and other STM32
 * definitions used by the button module.
 */
#include "stm32f3xx_hal.h"


/*
 * Button event flags.
 *
 * Each button is assigned one bit in a byte. This allows
 * multiple button events to be reported at the same time.
 *
 * For example:
 *
 * BUTTON_UP | BUTTON_START
 *
 * means that both the UP and START buttons were detected.
 */
#define BUTTON_UP      0x01U
#define BUTTON_DOWN    0x02U
#define BUTTON_START   0x04U


/*
 * Initializes the button hardware.
 *
 * The GPIO pins themselves are normally configured by
 * STM32CubeMX inside gpio.c. This function is available
 * for any additional button setup required by the application.
 */
void Buttons_Init(void);


/*
 * Checks the current state of all buttons.
 *
 * This function reads the button GPIO pins and returns event flags
 * indicating which buttons were pressed.
 *
 * The return value can be checked using the bitwise AND operator:
 *
 * if (Buttons_Update() & BUTTON_UP)
 * {
 *     // The UP button was pressed.
 * }
 *
 * Returns:
 * A combination of BUTTON_UP, BUTTON_DOWN, and BUTTON_START.
 * Returns 0 when no new button press is detected.
 */
uint8_t Buttons_Update(void);


/*
 * End of the header guard.
 */
#endif /* BUTTONS_H */
