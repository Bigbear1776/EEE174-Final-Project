
#ifndef DS18B20_H
#define DS18B20_H

#include "stm32f3xx_hal.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;

} DS18B20_Handle;

typedef enum
{
    DS18B20_OK = 0,
    DS18B20_NO_DEVICE,
    DS18B20_CRC_ERROR,
    DS18B20_TIMEOUT,
    DS18B20_INVALID_DATA

} DS18B20_Status;

uint8_t DS18B20_Reset(DS18B20_Handle *sensor);

DS18B20_Status DS18B20_ReadTemperature(
    DS18B20_Handle *sensor,
    float *temperature
);

DS18B20_Status DS18B20_StartConversion(
    DS18B20_Handle *sensor
);

DS18B20_Status DS18B20_ReadResult(
    DS18B20_Handle *sensor,
    float *temperature
);

#endif
