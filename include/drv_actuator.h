#ifndef DRV_ACTUATOR_H
#define DRV_ACTUATOR_H

#include "drv_device.h"

pl_device_t *drv_actuator_get_device(void);
pl_status_t  drv_actuator_get_state(pl_actuator_state_t *state);
pl_status_t  drv_actuator_register(void);
pl_status_t  drv_actuator_extend(void);
pl_status_t  drv_actuator_retract(void);
void         drv_actuator_fill_line_state(pl_actuator_state_t *dst);

#endif
