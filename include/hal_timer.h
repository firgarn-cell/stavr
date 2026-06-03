/**
 * @file hal_timer.h
 * @brief Таймер HAL для опроса датчиков и симуляции энкодера.
 */
#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#include <stdint.h>
#include "pl_types.h"

typedef void (PL_CALL *hal_timer_cb_t)(uint32_t tick_ms, void *context);

pl_status_t hal_timer_init(void);
void        hal_timer_shutdown(void);

pl_status_t hal_timer_register_callback(hal_timer_cb_t cb, void *context);
pl_status_t hal_timer_start(uint32_t period_ms);
void        hal_timer_stop(void);

uint32_t    hal_timer_get_ticks(void);
void        hal_timer_poll(void);  /**< Вызов из главного цикла (без потоков ОС). */

#endif /* HAL_TIMER_H */
