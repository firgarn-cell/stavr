#ifndef LINE_CONTROLLER_H
#define LINE_CONTROLLER_H

#include "pl_types.h"

pl_status_t line_controller_init(void);
void        line_controller_shutdown(void);

pl_status_t line_controller_start(void);
pl_status_t line_controller_stop(void);
pl_status_t line_controller_emergency_stop(void);
pl_status_t line_controller_reset_counters(void);

pl_status_t line_controller_get_state(pl_line_state_t *state);
void        line_controller_tick(uint32_t dt_ms);

#endif
