/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Main application header file.
  *
  * This file contains the common definitions, pin assignments,
  * and function declarations used throughout the application.
  ******************************************************************************
  */
/* USER CODE END Header */


/*
 * Define a unique name for this header file.
 *
 * This prevents the file from being included more than once
 * during compilation.
 */
#ifndef __MAIN_H
#define __MAIN_H


/*
 * This section allows the header file to be used by both
 * C and C++ source files.
 */
#ifdef __cplusplus
extern "C" {
#endif


/* Include the STM32 HAL library. */
#include "stm32f3xx_hal.h"


/* Private includes ----------------------------------------------------------*/
/*
 * Add any additional private header files here.
 *
 * For example:
 * #include "LCD.h"
 *
 * LCD.h can be included here if the LCD functions need to be
 * available throughout the project.
 */
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */


/* Exported types ------------------------------------------------------------*/
/*
 * User-defined structures, enumerations, or data types
 * that need to be shared between source files can be placed here.
 */
/* USER CODE BEGIN ET */

/* USER CODE END ET */


/* Exported constants --------------------------------------------------------*/
/*
 * Constants that need to be shared between multiple source files
 * can be placed in this section.
 */
/* USER CODE BEGIN EC */

/* USER CODE END EC */


/* Exported macros -----------------------------------------------------------*/
/*
 * Macros that need to be shared throughout the project
 * can be defined in this section.
 */
/* USER CODE BEGIN EM */

/* USER CODE END EM */


/* Exported function prototypes ----------------------------------------------*/

/*
 * Error_Handler is called when the program encounters
 * a critical error that it cannot recover from.
 */
void Error_Handler(void);


/* USER CODE BEGIN EFP */

/* USER CODE END EFP */


/* Private pin definitions ---------------------------------------------------*/

/*
 * MCO output pin.
 *
 * MCO is the Microcontroller Clock Output pin.
 */
#define MCO_Pin                GPIO_PIN_0
#define MCO_GPIO_Port          GPIOF


/*
 * Ice temperature sensor input pin.
 */
#define TEMP_ICE_Pin           GPIO_PIN_0
#define TEMP_ICE_GPIO_Port     GPIOA


/*
 * Up button input pin.
 */
#define BTN_UP_Pin             GPIO_PIN_1
#define BTN_UP_GPIO_Port       GPIOA


/*
 * Virtual COM port transmit pin.
 */
#define VCP_TX_Pin             GPIO_PIN_2
#define VCP_TX_GPIO_Port       GPIOA


/*
 * Down button input pin.
 */
#define BTN_DOWN_Pin           GPIO_PIN_3
#define BTN_DOWN_GPIO_Port     GPIOA


/*
 * Start button input pin.
 */
#define BTN_START_Pin          GPIO_PIN_4
#define BTN_START_GPIO_Port    GPIOA


/*
 * Plunge temperature sensor input pin.
 */
#define TEMP_PLUNGE_Pin        GPIO_PIN_7
#define TEMP_PLUNGE_GPIO_Port  GPIOA


/*
 * Flow sensor input pin.
 *
 * The flow sensor uses an external interrupt.
 */
#define FLOW_SENSOR_Pin        GPIO_PIN_0
#define FLOW_SENSOR_GPIO_Port  GPIOB
#define FLOW_SENSOR_EXTI_IRQn  EXTI0_IRQn


/*
 * Pump control output pin.
 */
#define PUMP_CTRL_Pin          GPIO_PIN_8
#define PUMP_CTRL_GPIO_Port    GPIOA


/*
 * Serial Wire Debug data pin.
 */
#define SWDIO_Pin              GPIO_PIN_13
#define SWDIO_GPIO_Port        GPIOA


/*
 * Serial Wire Debug clock pin.
 */
#define SWCLK_Pin              GPIO_PIN_14
#define SWCLK_GPIO_Port        GPIOA


/*
 * Virtual COM port receive pin.
 */
#define VCP_RX_Pin             GPIO_PIN_15
#define VCP_RX_GPIO_Port       GPIOA


/*
 * Status LED output pin.
 */
#define STATUS_LED_Pin         GPIO_PIN_3
#define STATUS_LED_GPIO_Port   GPIOB


/* USER CODE BEGIN Private defines */

/*
 * Add any additional project-specific pin definitions,
 * constants, or macros here.
 */

/* USER CODE END Private defines */


/*
 * End the C and C++ compatibility section.
 */
#ifdef __cplusplus
}
#endif


/*
 * End the header-file protection section.
 */
#endif /* __MAIN_H */
