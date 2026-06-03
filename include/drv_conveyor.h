#ifndef DRV_CONVEYOR_H
#define DRV_CONVEYOR_H

#include "drv_device.h"

pl_device_t *drv_conveyor_get_device(void);
pl_status_t  drv_conveyor_get_state(pl_conveyor_state_t *state);
pl_status_t  drv_conveyor_register(void);
void         drv_conveyor_tick(uint32_t dt_ms);

#endif
