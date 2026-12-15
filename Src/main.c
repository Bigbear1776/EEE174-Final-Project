/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main application program.
  *
  * This file controls the overall cold plunge system.
  *
  * The main program:
  * - Reads the push buttons.
  * - Takes temperature measurements.
  * - Controls the cooling pump.
  * - Updates the LCD.
  * - Sends diagnostic information through UART.
  ******************************************************************************
  */
/* USER CODE END Header */


/* Include the main application definitions. */
#include "main.h"

/* Include timer configuration and timer handles. */
#include "tim.h"

/* Include UART configuration and UART handles. */
#include "usart.h"

/* Include GPIO configuration and pin definitions. */
#include "gpio.h"

/* Include I2C configuration and the hi2c1 handle. */
#include "i2c.h"


/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/*
 * Standard C libraries.
 *
 * stdio.h provides snprintf(), which formats sensor values
 * and system information into text strings.
 *
 * string.h provides strlen(), which calculates the length
 * of UART messages before transmission.
 */
#include <stdio.h>
#include <string.h>


/*
 * LCD library files.
 *
 * lcd.h contains the simple application-level LCD functions.
 * stm32_lcd_i2c.h contains the lower-level LCD driver.
 */
#include "stm32_lcd_i2c.h"
#include "lcd.h"


/*
 * Project-specific modules.
 *
 * Each module handles one section of the controller:
 *
 * ds18b20.h:
 * Communicates with the temperature sensors.
 *
 * buttons.h:
 * Detects button presses and creates button events.
 *
 * pump.h:
 * Controls the cooling pump.
 *
 * controller.h:
 * Decides whether the system should be cooling,
 * idle, initializing, or in a fault state.
 */
#include "ds18b20.h"
#include "buttons.h"
#include "pump.h"
#include "controller.h"

/* USER CODE END Includes */


/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/*
 * Additional user-defined types could be placed here.
 *
 * The controller state and sensor types are already defined
 * in their own module header files.
 */

/* USER CODE END PTD */


/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/*
 * I2C address of the LCD backpack.
 *
 * This is the normal 7-bit I2C address. The LCD library shifts
 * it into the format required by the STM32 HAL functions.
 */
#define LCD_ADDRESS             0x27U


/*
 * The DS18B20 temperature sensor needs time to complete
 * a temperature conversion before the result can be read.
 *
 * This value is measured in milliseconds.
 */
#define TEMP_CONVERSION_MS      800U


/*
 * Setpoint limits.
 *
 * The user is allowed to adjust the desired plunge temperature
 * only within this safe operating range.
 */
#define SETPOINT_MIN            5.0f
#define SETPOINT_MAX            20.0f
#define SETPOINT_STEP           0.5f

/* USER CODE END PD */


/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/*
 * No private macros are currently required.
 */

/* USER CODE END PM */


/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/*
 * Stores the current state of the automatic controller.
 *
 * The state may represent conditions such as:
 * - Initialization.
 * - Idle operation.
 * - Cooling.
 * - Fault.
 */
Controller_State controller_state = CONTROLLER_INIT;


/*
 * Desired plunge temperature selected by the user.
 */
float setpoint = 10.0f;


/*
 * Indicates whether the user has enabled cooling.
 *
 * 0 = Cooling disabled.
 * 1 = Cooling enabled.
 */
uint8_t cooling_enabled = 0U;


/*
 * Temperature-conversion tracking variables.
 *
 * conversion_pending:
 * Indicates that the sensors are currently measuring temperature.
 *
 * temperatures_valid:
 * Indicates that both sensor readings were completed successfully.
 *
 * sample_available:
 * Indicates that at least one measurement attempt has occurred.
 */
uint8_t conversion_pending = 0U;
uint8_t temperatures_valid = 0U;
uint8_t sample_available = 0U;


/*
 * Stores the time at which the current temperature conversion began.
 *
 * HAL_GetTick() is used to compare this value against the required
 * conversion time without blocking the rest of the application.
 */
uint32_t conversion_start = 0U;


/*
 * LCD text buffers.
 *
 * Each buffer holds 16 visible characters plus one null terminator.
 * The null terminator is required because these are C strings.
 */
char lcd_line1[17];
char lcd_line2[17];


/*
 * Indicates whether the LCD successfully initialized.
 *
 * 0 = LCD unavailable.
 * 1 = LCD ready for use.
 */
uint8_t lcd_ready = 0U;


/*
 * UART diagnostic-message buffer.
 *
 * This buffer stores formatted system information before it
 * is transmitted through the virtual COM port.
 */
char uart_buffer[256];


/*
 * Latest temperature values from the two DS18B20 sensors.
 *
 * plunge_temp:
 * Temperature measured in the cold-plunge water.
 *
 * ice_temp:
 * Temperature measured near the ice or cooling source.
 *
 * delta_temp:
 * Difference between the plunge and ice temperatures.
 */
float plunge_temp = 0.0f;
float ice_temp = 0.0f;
float delta_temp = 0.0f;


/*
 * Temperature sensor configuration.
 *
 * Each sensor structure identifies the GPIO port and pin connected
 * to the sensor's one-wire data line.
 */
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


/*
 * Stores the status returned by the most recent operation
 * for each temperature sensor.
 */
DS18B20_Status plunge_status;
DS18B20_Status ice_status;

/* USER CODE END PV */


/* Private function prototypes -----------------------------------------------*/

/*
 * Configures the STM32 system clock and peripheral clock sources.
 */
void SystemClock_Config(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */


/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */


/**
  * @brief  Main application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /*
   * Code placed here runs before the main HAL initialization.
   * No user initialization is currently required at this point.
   */

  /* USER CODE END 1 */


  /* MCU Configuration--------------------------------------------------------*/

  /*
   * Reset the STM32 peripherals and initialize the HAL library.
   *
   * HAL_Init() also starts the system tick timer, which is later
   * used by HAL_Delay() and HAL_GetTick().
   */
  HAL_Init();


  /* USER CODE BEGIN Init */

  /*
   * Additional initialization code could be placed here.
   */

  /* USER CODE END Init */


  /*
   * Configure the system clock before starting the peripherals.
   */
  SystemClock_Config();


  /* USER CODE BEGIN SysInit */

  /*
   * Additional system-level initialization could be placed here.
   */

  /* USER CODE END SysInit */


  /*
   * Initialize all peripherals configured by STM32CubeMX.
   *
   * GPIO:
   * Configures buttons, sensors, pump control, and the status LED.
   *
   * I2C1:
   * Provides communication between the STM32 and LCD backpack.
   *
   * TIM2:
   * Provides the timer used by other parts of the application.
   *
   * USART2:
   * Sends diagnostic messages to a computer terminal.
   */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_USART2_UART_Init();


  /* USER CODE BEGIN 2 */

  /*
   * Initialize the project-specific hardware modules.
   */
  Pump_Init();
  Buttons_Init();


  /*
   * Start TIM2.
   *
   * The timer is used by the project for timing operations that
   * require more precision than the normal millisecond system tick.
   */
  HAL_TIM_Base_Start(&htim2);


  /*
   * Send a startup message through UART.
   *
   * This lets the user know that the microcontroller has completed
   * its basic initialization and that the system is running.
   */
  char startup_msg[] =
      "\r\nCold Plunge Controller v1.0\r\n"
      "Dual DS18B20 Temperature Test\r\n"
      "System initialized.\r\n\r\n";

  HAL_UART_Transmit(
      &huart2,
      (uint8_t *)startup_msg,
      strlen(startup_msg),
      HAL_MAX_DELAY
  );


  /*
   * Initialize the LCD using its 7-bit I2C address.
   */
  if (LCD_Init(LCD_ADDRESS) == HAL_OK)
  {
      /*
       * The LCD responded correctly and completed initialization.
       */
      lcd_ready = 1U;


      /*
       * Display a short startup message while the rest of the
       * application begins collecting temperature data.
       */
      LCD_PrintLine(0U, "Cold Plunge");
      LCD_PrintLine(1U, "Initializing...");


      /*
       * Keep the startup message visible for two seconds.
       */
      HAL_Delay(2000U);
  }
  else
  {
      /*
       * If the LCD does not respond, the rest of the system can
       * still operate. The error is reported through UART instead.
       */
      char msg[] = "LCD initialization failed\r\n";

      HAL_UART_Transmit(
          &huart2,
          (uint8_t *)msg,
          strlen(msg),
          HAL_MAX_DELAY
      );
  }


  /*
   * Make sure the pump starts in the OFF state.
   *
   * Resetting the GPIO output prevents the pump from starting
   * unexpectedly during system startup.
   */
  HAL_GPIO_WritePin(
      PUMP_CTRL_GPIO_Port,
      PUMP_CTRL_Pin,
      GPIO_PIN_RESET
  );

  /* USER CODE END 2 */


  /*
   * Main application loop.
   *
   * The controller continuously:
   * 1. Checks the buttons.
   * 2. Reads the temperature sensors.
   * 3. Updates the automatic controller.
   * 4. Controls the pump.
   * 5. Updates the LCD and UART output.
   */
  while (1)
  {
      /*
       * This flag prevents unnecessary LCD and UART updates.
       *
       * The display is refreshed when something meaningful changes,
       * such as a new temperature reading, button press, or controller
       * state change.
       */
      uint8_t refresh_display = 0U;


      /*
       * ================================================================
       * 1. PROCESS PUSH BUTTONS
       * ================================================================
       *
       * Buttons_Update() checks the physical buttons and returns
       * event flags describing which buttons were pressed.
       */
      uint8_t events = Buttons_Update();


      /*
       * Increase the desired temperature when the UP button is pressed.
       */
      if (events & BUTTON_UP)
      {
          setpoint += SETPOINT_STEP;

          /*
           * Prevent the setpoint from exceeding the maximum allowed
           * temperature.
           */
          if (setpoint > SETPOINT_MAX)
          {
              setpoint = SETPOINT_MAX;
          }
      }


      /*
       * Decrease the desired temperature when the DOWN button is pressed.
       */
      if (events & BUTTON_DOWN)
      {
          setpoint -= SETPOINT_STEP;

          /*
           * Prevent the setpoint from falling below the minimum allowed
           * temperature.
           */
          if (setpoint < SETPOINT_MIN)
          {
              setpoint = SETPOINT_MIN;
          }
      }


      /*
       * The START button toggles cooling.
       *
       * Cooling can be turned off at any time. It can only be turned
       * on when valid temperature readings are available, which helps
       * prevent the pump from operating without sensor feedback.
       */
      if (events & BUTTON_START)
      {
          if (cooling_enabled)
          {
              cooling_enabled = 0U;
          }
          else if (temperatures_valid)
          {
              cooling_enabled = 1U;
          }
      }


      /*
       * Any button event means that the display should be updated.
       */
      if (events != 0U)
      {
          refresh_display = 1U;
      }


      /*
       * ================================================================
       * 2. TEMPERATURE ACQUISITION
       * ================================================================
       *
       * The DS18B20 sensors require time to complete a conversion.
       * The program starts both conversions, continues running, and
       * reads the results only after TEMP_CONVERSION_MS has passed.
       *
       * This prevents the main loop from being blocked while waiting.
       */
      if (!conversion_pending)
      {
          /*
           * Start a temperature conversion on both sensors.
           */
          plunge_status =
              DS18B20_StartConversion(&plunge_sensor);

          ice_status =
              DS18B20_StartConversion(&ice_sensor);


          /*
           * Save the conversion start time so the program can
           * determine when the sensor results are ready.
           */
          conversion_start = HAL_GetTick();
          conversion_pending = 1U;


          /*
           * If either sensor failed to begin its conversion,
           * mark the readings as invalid and disable cooling.
           */
          if (plunge_status != DS18B20_OK ||
              ice_status != DS18B20_OK)
          {
              temperatures_valid = 0U;
              sample_available = 1U;
              cooling_enabled = 0U;
              refresh_display = 1U;
          }
      }
      else if ((HAL_GetTick() - conversion_start)
               >= TEMP_CONVERSION_MS)
      {
          /*
           * Enough time has passed for the sensors to complete
           * their conversions, so retrieve the results.
           */
          if (plunge_status == DS18B20_OK)
          {
              plunge_status =
                  DS18B20_ReadResult(
                      &plunge_sensor,
                      &plunge_temp
                  );
          }


          if (ice_status == DS18B20_OK)
          {
              ice_status =
                  DS18B20_ReadResult(
                      &ice_sensor,
                      &ice_temp
                  );
          }


          /*
           * The current conversion cycle is complete.
           */
          conversion_pending = 0U;
          sample_available = 1U;


          /*
           * Both sensors must succeed for the temperature sample
           * to be considered valid.
           */
          temperatures_valid =
              (plunge_status == DS18B20_OK &&
               ice_status == DS18B20_OK);


          /*
           * Calculate the difference between the plunge temperature
           * and the ice temperature when both values are valid.
           */
          if (temperatures_valid)
          {
              delta_temp = plunge_temp - ice_temp;
          }
          else
          {
              /*
               * A sensor failure is a safety condition, so cooling
               * is disabled until valid readings return.
               */
              cooling_enabled = 0U;
          }


          /*
           * A new sensor result should appear on the display.
           */
          refresh_display = 1U;


          /*
           * Toggle the status LED each time a complete temperature
           * measurement cycle finishes.
           *
           * This provides a visual indication that the controller
           * is still operating.
           */
          HAL_GPIO_TogglePin(
              STATUS_LED_GPIO_Port,
              STATUS_LED_Pin
          );
      }


      /*
       * ================================================================
       * 3. AUTOMATIC TEMPERATURE CONTROL
       * ================================================================
       *
       * The controller module evaluates the current temperatures,
       * setpoint, cooling request, and sensor status.
       */
      Controller_State previous_state =
          controller_state;


      /*
       * Determine the next operating state.
       *
       * The controller decides whether the system should be:
       * - Initializing.
       * - Idle.
       * - Cooling.
       * - In a fault condition.
       */
      controller_state = Controller_Update(
          previous_state,
          sample_available,
          temperatures_valid,
          cooling_enabled,
          plunge_temp,
          ice_temp,
          setpoint
      );


      /*
       * A controller fault always disables cooling.
       *
       * This prevents the pump from operating when the controller
       * detects unsafe or unreliable conditions.
       */
      if (controller_state == CONTROLLER_FAULT)
      {
          cooling_enabled = 0U;
      }


      /*
       * Convert the controller state into a physical pump command.
       *
       * The pump operates only when the controller is in the
       * CONTROLLER_COOLING state.
       */
      Pump_SetState(
          controller_state == CONTROLLER_COOLING
      );


      /*
       * If the controller changed state, the LCD and UART should
       * show the new operating condition.
       */
      if (controller_state != previous_state)
      {
          refresh_display = 1U;
      }


      /*
       * ================================================================
       * 4. LCD AND UART OUTPUT
       * ================================================================
       *
       * Only update the user interface when the information has
       * changed. This reduces unnecessary LCD traffic and keeps
       * the UART output easier to read.
       */
      if (refresh_display)
      {
          /*
           * Before the first successful sample, tell the user that
           * the controller is waiting for sensor data.
           */
          if (!sample_available)
          {
              snprintf(
                  lcd_line1,
                  sizeof(lcd_line1),
                  "Reading sensors"
              );

              snprintf(
                  lcd_line2,
                  sizeof(lcd_line2),
                  "Please wait..."
              );

              snprintf(
                  uart_buffer,
                  sizeof(uart_buffer),
                  "Waiting for temperature data\r\n"
              );
          }


          /*
           * Display normal operating information when both
           * temperature sensors are working.
           */
          else if (temperatures_valid)
          {
              /*
               * First LCD row:
               * P = plunge temperature.
               * I = ice temperature.
               */
              snprintf(
                  lcd_line1,
                  sizeof(lcd_line1),
                  "P:%5.1f I:%5.1f",
                  plunge_temp,
                  ice_temp
              );


              /*
               * Second LCD row:
               * Display the selected setpoint and pump state.
               */
              snprintf(
                  lcd_line2,
                  sizeof(lcd_line2),
                  "SET:%4.1f P:%s",
                  setpoint,
                  Pump_GetState() ? "ON" : "OFF"
              );


              /*
               * Send more detailed information through UART.
               *
               * UART provides more space than the 16x2 LCD, so it
               * can display additional values such as delta temperature,
               * controller state, and whether cooling is enabled.
               */
              snprintf(
                  uart_buffer,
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
                  Controller_StateName(controller_state)
              );
          }


          /*
           * Display a sensor fault message when one or both
           * temperature sensors fail.
           */
          else
          {
              snprintf(
                  lcd_line1,
                  sizeof(lcd_line1),
                  "SENSOR FAULT"
              );

              snprintf(
                  lcd_line2,
                  sizeof(lcd_line2),
                  "PL:%d ICE:%d",
                  (int)plunge_status,
                  (int)ice_status
              );

              snprintf(
                  uart_buffer,
                  sizeof(uart_buffer),
                  "SENSOR FAULT | "
                  "Plunge: %d | Ice: %d\r\n",
                  (int)plunge_status,
                  (int)ice_status
              );
          }


          /*
           * Update both LCD rows if the LCD initialized correctly.
           *
           * If either write fails, mark the LCD as unavailable.
           * The rest of the controller can continue operating and
           * reporting information through UART.
           */
          if (lcd_ready)
          {
              if (LCD_PrintLine(0U, lcd_line1) != HAL_OK ||
                  LCD_PrintLine(1U, lcd_line2) != HAL_OK)
              {
                  lcd_ready = 0U;
              }
          }


          /*
           * Send the diagnostic message through USART2.
           *
           * The timeout is limited so that a UART problem does not
           * permanently stop the controller loop.
           */
          HAL_UART_Transmit(
              &huart2,
              (uint8_t *)uart_buffer,
              strlen(uart_buffer),
              100U
          );
      }


      /*
       * Small delay to prevent the main loop from running
       * unnecessarily fast and using all available processor time.
       */
      HAL_Delay(1U);
  }
}


/**
  * @brief System Clock Configuration
  * @retval None
  *
  * This function configures the clock sources used by the
  * microcontroller and its peripherals.
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};


  /*
   * Configure the internal high-speed oscillator.
   *
   * The HSI oscillator is used as the source for the PLL.
   * The PLL then increases the clock frequency used by the CPU.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue =
      RCC_HSICALIBRATION_DEFAULT;

  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;


  /*
   * Apply the oscillator configuration.
   *
   * If the configuration fails, the program enters the error handler
   * because the rest of the application cannot operate reliably
   * without a valid system clock.
   */
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }


  /*
   * Configure the CPU, AHB, and APB bus clocks.
   */
  RCC_ClkInitStruct.ClockType =
      RCC_CLOCKTYPE_HCLK |
      RCC_CLOCKTYPE_SYSCLK |
      RCC_CLOCKTYPE_PCLK1 |
      RCC_CLOCKTYPE_PCLK2;

  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;


  /*
   * Apply the bus-clock configuration.
   */
  if (HAL_RCC_ClockConfig(
          &RCC_ClkInitStruct,
          FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }


  /*
   * Select the clock source used by the I2C1 peripheral.
   *
   * I2C1 uses the internal HSI clock in this project.
   */
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;


  /*
   * Apply the peripheral clock configuration.
   */
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}


/* USER CODE BEGIN 4 */

/*
 * Additional user functions can be added here.
 *
 * Keeping custom functions in this section helps prevent
 * STM32CubeMX from overwriting them when code is regenerated.
 */

/* USER CODE END 4 */


/**
  * @brief  Handles unrecoverable system errors.
  * @retval None
  *
  * This function is called when a critical HAL initialization
  * or clock configuration fails.
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */

  /*
   * Disable interrupts so the system remains in a controlled
   * error state instead of continuing with invalid hardware settings.
   */
  __disable_irq();


  /*
   * Remain here permanently.
   *
   * In a finished project, this section could be expanded to:
   * - Turn on an error LED.
   * - Send an error message through UART.
   * - Reset the microcontroller.
   */
  while (1)
  {
  }

  /* USER CODE END Error_Handler_Debug */
}


#ifdef USE_FULL_ASSERT

/**
  * @brief  Reports the source file and line number of an assertion failure.
  * @param  file: Source file where the failure occurred.
  * @param  line: Line number where the failure occurred.
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */

  /*
   * This function is used when full assertion checking is enabled.
   *
   * The file and line parameters identify the location where
   * an invalid parameter was detected.
   *
   * A UART message could be added here for debugging.
   */

  (void)file;
  (void)line;

  /* USER CODE END 6 */
}

#endif /* USE_FULL_ASSERT */
