
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <stdint.h>

/* Controller configuration */

#define TEMP_HYSTERESIS  0.5f
#define DELTA_START      2.0f
#define DELTA_STOP       1.0f


/* Controller operating states */

typedef enum
{
    CONTROLLER_INIT = 0,
    CONTROLLER_IDLE,
    CONTROLLER_MONITORING,
    CONTROLLER_COOLING,
    CONTROLLER_FAULT

} Controller_State;


/* Update the controller state */

Controller_State Controller_Update(
    Controller_State previous,
    uint8_t sample_available,
    uint8_t temperatures_valid,
    uint8_t cooling_enabled,
    float plunge_temp,
    float ice_temp,
    float setpoint
);


/* Return state name for diagnostics */

const char *Controller_StateName(
    Controller_State state
);

#endif
