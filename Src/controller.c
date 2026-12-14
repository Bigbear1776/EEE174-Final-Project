
#include "controller.h"


Controller_State Controller_Update(
    Controller_State previous,
    uint8_t sample_available,
    uint8_t temperatures_valid,
    uint8_t cooling_enabled,
    float plunge_temp,
    float ice_temp,
    float setpoint)
{
    /* Wait for initial sensor readings */

    if (!sample_available)
    {
        return CONTROLLER_INIT;
    }


    /* Sensor fault protection */

    if (!temperatures_valid)
    {
        return CONTROLLER_FAULT;
    }


    /* User has disabled cooling */

    if (!cooling_enabled)
    {
        return CONTROLLER_IDLE;
    }


    /* Calculate temperature differential */

    float delta = plunge_temp - ice_temp;


    /* Pump is currently running */

    if (previous == CONTROLLER_COOLING)
    {
        /* Check pump shutdown conditions */

        if (plunge_temp <= setpoint - TEMP_HYSTERESIS ||
            delta <= DELTA_STOP)
        {
            return CONTROLLER_MONITORING;
        }

        /* Continue cooling */

        return CONTROLLER_COOLING;
    }


    /* Pump is currently OFF */

    if (plunge_temp >= setpoint + TEMP_HYSTERESIS &&
        delta >= DELTA_START)
    {
        return CONTROLLER_COOLING;
    }


    /* Cooling conditions not satisfied */

    return CONTROLLER_MONITORING;
}


/* Convert state into readable text */

const char *Controller_StateName(
    Controller_State state)
{
    switch (state)
    {
        case CONTROLLER_INIT:
            return "INIT";

        case CONTROLLER_IDLE:
            return "IDLE";

        case CONTROLLER_MONITORING:
            return "MONITORING";

        case CONTROLLER_COOLING:
            return "COOLING";

        case CONTROLLER_FAULT:
            return "FAULT";

        default:
            return "UNKNOWN";
    }
}
