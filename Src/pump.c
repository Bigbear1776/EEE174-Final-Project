
#include "pump.h"
#include "main.h"

static uint8_t pump_state = 0;


/* Initialize pump in OFF state */

void Pump_Init(void)
{
    Pump_Off();
}


/* Turn pump ON */

void Pump_On(void)
{
    HAL_GPIO_WritePin(
        PUMP_CTRL_GPIO_Port,
        PUMP_CTRL_Pin,
        GPIO_PIN_SET);

    pump_state = 1;
}


/* Turn pump OFF */

void Pump_Off(void)
{
    HAL_GPIO_WritePin(
        PUMP_CTRL_GPIO_Port,
        PUMP_CTRL_Pin,
        GPIO_PIN_RESET);

    pump_state = 0;
}


/* Set desired pump state */

void Pump_SetState(uint8_t state)
{
    if (state)
    {
        Pump_On();
    }
    else
    {
        Pump_Off();
    }
}


/* Retrieve commanded pump state */

uint8_t Pump_GetState(void)
{
    return pump_state;
}
