/**
 * @file line_controller.c
 * @brief Логика автомата производственной линии (подача → обработка → выдача).
 */
#include "line_controller.h"
#include "drv_conveyor.h"
#include "drv_sensor.h"
#include "drv_actuator.h"
#include "modbus_slave.h"
#include <string.h>

typedef enum line_fsm_state {
    LINE_IDLE = 0,
    LINE_RUNNING,
    LINE_WAIT_OUT,
    LINE_FAULT
} line_fsm_state_t;

static line_fsm_state_t g_fsm;
static pl_line_state_t  g_line;
static uint32_t         g_actuator_hold_ms;
static uint32_t         g_fsm_timer_ms;
static bool             g_initialized;

static void line_refresh_state(void)
{
    drv_conveyor_get_state(&g_line.conveyor);
    drv_sensor_fill_line_state(&g_line);
    drv_actuator_fill_line_state(&g_line.actuator);
    modbus_slave_sync_registers(&g_line);
}

pl_status_t line_controller_init(void)
{
    memset(&g_line, 0, sizeof(g_line));
    g_fsm            = LINE_IDLE;
    g_actuator_hold_ms = 0;
    g_fsm_timer_ms   = 0;
    g_initialized    = true;
    line_refresh_state();
    return PL_OK;
}

void line_controller_shutdown(void)
{
    g_initialized = false;
}

pl_status_t line_controller_start(void)
{
    if (!g_initialized) return PL_NOT_INITIALIZED;
    if (g_line.conveyor.emergency_stop) return PL_HARDWARE_FAULT;

    pl_device_t *dev = drv_conveyor_get_device();
    if (!dev || !dev->ops->ioctl)
        return PL_NOT_INITIALIZED;

    pl_conveyor_state_t conv;
    drv_conveyor_get_state(&conv);

    pl_status_t st = dev->ops->ioctl(dev->context, 1, NULL, 0, NULL, 0, NULL);
    if (st == PL_OK) {
        g_fsm = LINE_RUNNING;
        if (conv.speed_rpm == 0)
            conv.speed_rpm = 600;
        dev->ops->write(dev->context, &conv.speed_rpm, sizeof(conv.speed_rpm));
    }
    line_refresh_state();
    return st;
}

pl_status_t line_controller_stop(void)
{
    if (!g_initialized) return PL_NOT_INITIALIZED;
    pl_device_t *dev = drv_conveyor_get_device();
    if (dev && dev->ops->ioctl)
        dev->ops->ioctl(dev->context, 2, NULL, 0, NULL, 0, NULL);
    g_fsm = LINE_IDLE;
    drv_actuator_retract();
    line_refresh_state();
    return PL_OK;
}

pl_status_t line_controller_reset_counters(void)
{
    if (!g_initialized) return PL_NOT_INITIALIZED;
    g_line.parts_processed = 0;
    g_line.fault_events    = 0;
    line_refresh_state();
    return PL_OK;
}

pl_status_t line_controller_emergency_stop(void)
{
    if (!g_initialized) return PL_NOT_INITIALIZED;
    pl_device_t *dev = drv_conveyor_get_device();
    if (dev && dev->ops->ioctl)
        dev->ops->ioctl(dev->context, 3, NULL, 0, NULL, 0, NULL);
    g_fsm = LINE_FAULT;
    g_line.fault_events++;
    drv_actuator_retract();
    line_refresh_state();
    return PL_OK;
}

pl_status_t line_controller_get_state(pl_line_state_t *state)
{
    if (!state || !g_initialized) return PL_INVALID_PARAM;
    line_refresh_state();
    *state = g_line;
    return PL_OK;
}

void line_controller_tick(uint32_t dt_ms)
{
    if (!g_initialized) return;

    drv_conveyor_tick(dt_ms);
    line_refresh_state();

    bool in_trig  = drv_sensor_is_triggered(PL_DEV_SENSOR_IN);
    bool out_trig = drv_sensor_is_triggered(PL_DEV_SENSOR_OUT);

    switch (g_fsm) {
    case LINE_IDLE:
        break;

    case LINE_RUNNING:
        if (in_trig && !g_line.actuator.extended) {
            /* Деталь на входе — выдвинуть отбраковщик (учебная операция). */
            drv_actuator_extend();
            g_actuator_hold_ms = 0;
            g_fsm = LINE_WAIT_OUT;
        }
        break;

    case LINE_WAIT_OUT:
        g_actuator_hold_ms += dt_ms;
        if (out_trig) {
            g_line.parts_processed++;
            drv_actuator_retract();
            g_fsm = LINE_RUNNING;
            g_fsm_timer_ms = 0;
        } else if (g_actuator_hold_ms > 5000) {
            /* Таймаут — авария. */
            g_line.fault_events++;
            line_controller_emergency_stop();
        }
        break;

    case LINE_FAULT:
        g_fsm_timer_ms += dt_ms;
        break;
    }

    line_refresh_state();
}
