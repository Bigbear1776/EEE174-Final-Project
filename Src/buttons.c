
#include "buttons.h"
#include "main.h"

#define DEBOUNCE_MS 30U

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    GPIO_PinState raw_state;
    GPIO_PinState stable_state;
    uint32_t change_time;
    uint8_t event_mask;

} Button_Handle;


static Button_Handle buttons[] =
{
    {
        .port = BTN_UP_GPIO_Port,
        .pin = BTN_UP_Pin,
        .event_mask = BUTTON_UP
    },
    {
        .port = BTN_DOWN_GPIO_Port,
        .pin = BTN_DOWN_Pin,
        .event_mask = BUTTON_DOWN
    },
    {
        .port = BTN_START_GPIO_Port,
        .pin = BTN_START_Pin,
        .event_mask = BUTTON_START
    }
};


void Buttons_Init(void)
{
    for (uint8_t i = 0; i < 3; i++)
    {
        buttons[i].raw_state =
            HAL_GPIO_ReadPin(buttons[i].port,
                             buttons[i].pin);

        buttons[i].stable_state =
            buttons[i].raw_state;

        buttons[i].change_time = HAL_GetTick();
    }
}


uint8_t Buttons_Update(void)
{
    uint8_t events = 0;
    uint32_t now = HAL_GetTick();

    for (uint8_t i = 0; i < 3; i++)
    {
        Button_Handle *b = &buttons[i];

        GPIO_PinState reading =
            HAL_GPIO_ReadPin(b->port, b->pin);

        /* Detect a raw input change */

        if (reading != b->raw_state)
        {
            b->raw_state = reading;
            b->change_time = now;
        }

        /* Accept only a stable input change */

        if ((now - b->change_time >= DEBOUNCE_MS) &&
            (b->stable_state != b->raw_state))
        {
            b->stable_state = b->raw_state;

            /* Generate event on falling edge */

            if (b->stable_state == GPIO_PIN_RESET)
            {
                events |= b->event_mask;
            }
        }
    }

    return events;
}
