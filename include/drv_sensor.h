#ifndef DRV_SENSOR_H
#define DRV_SENSOR_H

#include "drv_device.h"

pl_device_t *drv_sensor_get_device_in(void);
pl_device_t *drv_sensor_get_device_out(void);
pl_status_t  drv_sensor_register(void);
pl_status_t  drv_sensor_inject(pl_device_id_t id, bool triggered);
bool         drv_sensor_is_triggered(pl_device_id_t id);
void         drv_sensor_fill_line_state(pl_line_state_t *line);

#endif
