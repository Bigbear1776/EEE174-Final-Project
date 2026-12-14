/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "i2c.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdio.h>
#include <stm32_lcd_i2c.h>
#include <string.h>
#include "ds18b20.h"
#include "lcd.h"
#include "buttons.h"
#include "pump.h"
#include "controller.h"

/* USER CODE END Includes */


/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LCD_ADDRESS 0x27
#define TEMP_CONVERSION_MS  800U

#define SETPOINT_MIN        5.0f
#define SETPOINT_MAX        20.0f
#define SETPOINT_STEP       0.5f

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/


/* USER CODE BEGIN PV */

Controller_State controller_state = CONTROLLER_INIT;

float setpoint = 10.0f;

uint8_t cooling_enabled = 0;

uint8_t conversion_pending = 0;
uint8_t temperatures_valid = 0;
uint8_t sample_available = 0;

uint32_t conversion_start = 0;

char lcd_line1[17];
char lcd_line2[17];

uint8_t lcd_ready = 0;

char uart_buffer[256];

float plunge_temp = 0.0f;
float ice_temp = 0.0f;
float delta_temp = 0.0f;

DS18B20_Handle plunge_sensor =
{
    .port = TEMP_PLUNGE_GPIO_Port,
    .pin = TEMP_PLUNGE_Pin
};

DS18B20_Handle ice_sensor =
{
    .port = TEMP_ICE_GPIO_Port,
    .pin = TEMP_ICE_Pin
};

DS18B20_Status plunge_status;
DS18B20_Status ice_status;

/* USER CODE END PV */


/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_USART2_UART_Init();

  /* USER CODE BEGIN 2 */

  Pump_Init();
  Buttons_Init();
  // Start microsecond timer
  HAL_TIM_Base_Start(&htim2);

  char startup_msg[] =
      "\r\nCold Plunge Controller v1.0\r\n"
      "Dual DS18B20 Temperature Test\r\n"
      "System initialized.\r\n\r\n";

  HAL_UART_Transmit(&huart2,
                    (uint8_t *)startup_msg,
                    strlen(startup_msg),
                    HAL_MAX_DELAY);

  /* Initialize LCD */

  if (LCD_Init(LCD_ADDRESS) == HAL_OK)
  {
      lcd_ready = 1;

      LCD_PrintLine(0, "Cold Plunge");
      LCD_PrintLine(1, "Initializing...");

      HAL_Delay(2000);
  }
  else
  {
      char msg[] = "LCD initialization failed\r\n";

      HAL_UART_Transmit(&huart2,
                        (uint8_t *)msg,
                        strlen(msg),
                        HAL_MAX_DELAY);
  }



  HAL_GPIO_WritePin(PUMP_CTRL_GPIO_Port,
                    PUMP_CTRL_Pin,
                    GPIO_PIN_RESET);

  /* USER CODE END 2 */


  /* Infinite loop */




  /* USER CODE BEGIN WHILE */

  while (1)
  {
      /* USER CODE END WHILE */

      /* USER CODE BEGIN 3 */

      uint8_t refresh_display = 0;


      /* ===================================
         1. PROCESS PUSH BUTTONS
         =================================== */

      uint8_t events = Buttons_Update();

      if (events & BUTTON_UP)
      {
          setpoint += SETPOINT_STEP;

          if (setpoint > SETPOINT_MAX)
          {
              setpoint = SETPOINT_MAX;
          }
      }

      if (events & BUTTON_DOWN)
      {
          setpoint -= SETPOINT_STEP;

          if (setpoint < SETPOINT_MIN)
          {
              setpoint = SETPOINT_MIN;
          }
      }

      if (events & BUTTON_START)
      {
          if (cooling_enabled)
          {
              cooling_enabled = 0;
          }
          else if (temperatures_valid)
          {
              cooling_enabled = 1;
          }
      }

      if (events != 0)
      {
          refresh_display = 1;
      }


      /* ===================================
         2. TEMPERATURE ACQUISITION
         =================================== */

      if (!conversion_pending)
      {
          /* Start both conversions */

          plunge_status =
              DS18B20_StartConversion(&plunge_sensor);

          ice_status =
              DS18B20_StartConversion(&ice_sensor);

          conversion_start = HAL_GetTick();
          conversion_pending = 1;

          if (plunge_status != DS18B20_OK ||
              ice_status != DS18B20_OK)
          {
              temperatures_valid = 0;
              sample_available = 1;
              cooling_enabled = 0;
              refresh_display = 1;
          }
      }
      else if (HAL_GetTick() - conversion_start
               >= TEMP_CONVERSION_MS)
      {
          /* Retrieve both temperature results */

          if (plunge_status == DS18B20_OK)
          {
              plunge_status =
                  DS18B20_ReadResult(
                      &plunge_sensor,
                      &plunge_temp);
          }

          if (ice_status == DS18B20_OK)
          {
              ice_status =
                  DS18B20_ReadResult(
                      &ice_sensor,
                      &ice_temp);
          }

          conversion_pending = 0;
          sample_available = 1;

          temperatures_valid =
              (plunge_status == DS18B20_OK &&
               ice_status == DS18B20_OK);

          if (temperatures_valid)
          {
              delta_temp = plunge_temp - ice_temp;
          }
          else
          {
              cooling_enabled = 0;
          }

          refresh_display = 1;

          HAL_GPIO_TogglePin(STATUS_LED_GPIO_Port,
                             STATUS_LED_Pin);
      }



      /* ===================================
         3. AUTOMATIC TEMPERATURE CONTROL
         =================================== */

      /* Save the previous controller state */

      Controller_State previous_state =
          controller_state;


      /* Evaluate the current operating conditions */

      controller_state = Controller_Update(
          previous_state,
          sample_available,
          temperatures_valid,
          cooling_enabled,
          plunge_temp,
          ice_temp,
          setpoint
      );


      /* Disable cooling when a fault occurs */

      if (controller_state == CONTROLLER_FAULT)
      {
          cooling_enabled = 0;
      }


      /* Update the physical pump command */

      Pump_SetState(
          controller_state == CONTROLLER_COOLING
      );


      /* Refresh display when state changes */

      if (controller_state != previous_state)
      {
          refresh_display = 1;
      }


      /* ===================================
         4. LCD AND UART OUTPUT
         =================================== */

      if (refresh_display)
      {
          if (!sample_available)
          {
              snprintf(lcd_line1,
                       sizeof(lcd_line1),
                       "Reading sensors");

              snprintf(lcd_line2,
                       sizeof(lcd_line2),
                       "Please wait...");

              snprintf(uart_buffer,
                       sizeof(uart_buffer),
                       "Waiting for temperature data\r\n");
          }
          else if (temperatures_valid)
          {
              /* LCD first row: temperatures */

              snprintf(lcd_line1,
                       sizeof(lcd_line1),
                       "P:%5.1f I:%5.1f",
                       plunge_temp,
                       ice_temp);


              /* LCD second row: setpoint and pump */

              snprintf(lcd_line2,
                       sizeof(lcd_line2),
                       "SET:%4.1f P:%s",
                       setpoint,
                       Pump_GetState() ? "ON" : "OFF");


              /* UART diagnostics */

              snprintf(uart_buffer,
                       sizeof(uart_buffer),
                       "Plunge: %.2f C | "
                       "Ice: %.2f C | "
                       "Delta T: %.2f C | "
                       "Setpoint: %.1f C | "
                       "Enabled: %s | "
                       "Pump: %s | "
                       "State: %s\r\n",
                       plunge_temp,
                       ice_temp,
                       delta_temp,
                       setpoint,
                       cooling_enabled ? "YES" : "NO",
                       Pump_GetState() ? "ON" : "OFF",
                       Controller_StateName(controller_state));
          }
          else
          {
              snprintf(lcd_line1,
                       sizeof(lcd_line1),
                       "SENSOR FAULT");

              snprintf(lcd_line2,
                       sizeof(lcd_line2),
                       "PL:%d ICE:%d",
                       (int)plunge_status,
                       (int)ice_status);

              snprintf(uart_buffer,
                       sizeof(uart_buffer),
                       "SENSOR FAULT | "
                       "Plunge: %d | Ice: %d\r\n",
                       (int)plunge_status,
                       (int)ice_status);
          }

          /* Update LCD */

          if (lcd_ready)
          {
              if (LCD_PrintLine(0, lcd_line1) != HAL_OK ||
                  LCD_PrintLine(1, lcd_line2) != HAL_OK)
              {
                  lcd_ready = 0;
              }
          }

          /* Send UART diagnostics */

          HAL_UART_Transmit(
              &huart2,
              (uint8_t *)uart_buffer,
              strlen(uart_buffer),
              100);
      }

      HAL_Delay(1);
  }

  /* USER CODE END 3 */


}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
