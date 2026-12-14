
#include "ds18b20.h"
#include "tim.h"

/* DS18B20 Commands */

#define SKIP_ROM          0xCC
#define CONVERT_T         0x44
#define READ_SCRATCHPAD   0xBE


/* Microsecond delay using TIM2 */

static void delay_us(uint32_t us)
{
    uint32_t start = __HAL_TIM_GET_COUNTER(&htim2);

    while ((uint32_t)(
        __HAL_TIM_GET_COUNTER(&htim2) - start) < us)
    {
    }
}


/* Pull the open-drain bus low */

static void bus_low(DS18B20_Handle *sensor)
{
    sensor->port->BSRR =
        ((uint32_t)sensor->pin << 16U);
}


/* Release the open-drain bus */

static void bus_release(DS18B20_Handle *sensor)
{
    sensor->port->BSRR = sensor->pin;
}


/* Read the current bus state */

static uint8_t bus_read(DS18B20_Handle *sensor)
{
    return (sensor->port->IDR & sensor->pin) ? 1 : 0;
}


/* Reset pulse and presence detection */

uint8_t DS18B20_Reset(DS18B20_Handle *sensor)
{
    uint8_t presence;

    bus_release(sensor);
    delay_us(10);

    /* Check for a stuck-low bus */
    if (!bus_read(sensor))
    {
        return 0;
    }

    bus_low(sensor);
    delay_us(500);

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    bus_release(sensor);
    delay_us(70);

    presence = !bus_read(sensor);

    __set_PRIMASK(primask);

    delay_us(420);

    return presence && bus_read(sensor);
}


/* Write one bit */

static void write_bit(DS18B20_Handle *sensor,
                      uint8_t bit)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    bus_low(sensor);

    if (bit)
    {
        delay_us(6);
        bus_release(sensor);
        __set_PRIMASK(primask);

        delay_us(64);
    }
    else
    {
        delay_us(65);
        bus_release(sensor);
        __set_PRIMASK(primask);

        delay_us(5);
    }
}


/* Read one bit */

static uint8_t read_bit(DS18B20_Handle *sensor)
{
    uint8_t bit;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    bus_low(sensor);

    uint32_t start = __HAL_TIM_GET_COUNTER(&htim2);

    while ((uint32_t)(
        __HAL_TIM_GET_COUNTER(&htim2) - start) < 3U)
    {
    }

    bus_release(sensor);

    while ((uint32_t)(
        __HAL_TIM_GET_COUNTER(&htim2) - start) < 12U)
    {
    }

    bit = bus_read(sensor);

    __set_PRIMASK(primask);

    delay_us(58);

    return bit;
}


/* Write one byte, LSB first */

static void write_byte(DS18B20_Handle *sensor,
                       uint8_t data)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        write_bit(sensor, data & 0x01);
        data >>= 1;
    }
}


/* Read one byte, LSB first */

static uint8_t read_byte(DS18B20_Handle *sensor)
{
    uint8_t data = 0;

    for (uint8_t i = 0; i < 8; i++)
    {
        data |= (read_bit(sensor) << i);
    }

    return data;
}


/* Dallas/Maxim CRC-8 calculation */

static uint8_t crc8(const uint8_t *data,
                    uint8_t length)
{
    uint8_t crc = 0;

    while (length--)
    {
        uint8_t value = *data++;

        for (uint8_t i = 0; i < 8; i++)
        {
            uint8_t mix = (crc ^ value) & 0x01;

            crc >>= 1;

            if (mix)
            {
                crc ^= 0x8C;
            }

            value >>= 1;
        }
    }

    return crc;
}



/* Start temperature conversion without waiting */

DS18B20_Status DS18B20_StartConversion(
    DS18B20_Handle *sensor)
{
    if (!DS18B20_Reset(sensor))
    {
        return DS18B20_NO_DEVICE;
    }

    write_byte(sensor, SKIP_ROM);
    write_byte(sensor, CONVERT_T);

    return DS18B20_OK;
}


/* Retrieve completed temperature conversion */

DS18B20_Status DS18B20_ReadResult(
    DS18B20_Handle *sensor,
    float *temperature)
{
    uint8_t scratchpad[9];

    if (!read_bit(sensor))
    {
        return DS18B20_TIMEOUT;
    }

    if (!DS18B20_Reset(sensor))
    {
        return DS18B20_NO_DEVICE;
    }

    write_byte(sensor, SKIP_ROM);
    write_byte(sensor, READ_SCRATCHPAD);

    for (uint8_t i = 0; i < 9; i++)
    {
        scratchpad[i] = read_byte(sensor);
    }

    if (crc8(scratchpad, 8) != scratchpad[8])
    {
        return DS18B20_CRC_ERROR;
    }

    if ((scratchpad[4] & 0x9F) != 0x1F)
    {
        return DS18B20_INVALID_DATA;
    }

    int16_t raw = (int16_t)(
        ((uint16_t)scratchpad[1] << 8) |
        scratchpad[0]
    );

    float result = (float)raw / 16.0f;

    if (result < -55.0f || result > 125.0f)
    {
        return DS18B20_INVALID_DATA;
    }

    *temperature = result;

    return DS18B20_OK;
}


/* Original blocking function for compatibility */

DS18B20_Status DS18B20_ReadTemperature(
    DS18B20_Handle *sensor,
    float *temperature)
{
    DS18B20_Status status;

    status = DS18B20_StartConversion(sensor);

    if (status != DS18B20_OK)
    {
        return status;
    }

    HAL_Delay(800);

    return DS18B20_ReadResult(sensor, temperature);
}

