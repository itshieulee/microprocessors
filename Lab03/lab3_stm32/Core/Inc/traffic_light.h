#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include "main.h"

int traffic_config_valid(void);
/* color: 0 = red, 1 = amber, 2 = green; effective seconds for normal mode. */
int traffic_effective_duration(unsigned int color);
void reset_state(void);
void fsm_traffic_light(void);

#endif
