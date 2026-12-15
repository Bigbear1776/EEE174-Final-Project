/*
 * i2c.h
 *
 * This header file contains the declarations for the
 * I2C1 peripheral used by the STM32 application.
 *
 * The I2C peripheral is used by the LCD library to communicate
 * with the LCD through its I2C backpack.
 */


/*
 * Header guard.
 *
 * This prevents the file from being included more than once
 * during compilation.
 */
#ifndef __I2C_H__
#define __I2C_H__


/*
 * This section allows the header to be used by both
 * C and C++ source files.
 */
#ifdef __cplusplus
extern "C" {
#endif


/*
 * Include main.h.
 *
 * main.h includes the STM32 HAL library, which provides
 * the I2C_HandleTypeDef data type.
 */
#include "main.h"


/*
 * External declaration of the I2C1 handle.
 *
 * The actual hi2c1 variable is created in the corresponding
 * i2c.c file. The extern keyword allows other files, such as
 * the LCD library, to use that same I2C handle.
 */
extern I2C_HandleTypeDef hi2c1;


/*
 * Initializes the I2C1 peripheral.
 *
 * This function is normally generated and implemented
 * automatically by STM32CubeMX inside i2c.c.
 */
void MX_I2C1_Init(void);


/*
 * End the C and C++ compatibility section.
 */
#ifdef __cplusplus
}
#endif


/*
 * End of the header guard.
 */
#endif /* __I2C_H__ */
