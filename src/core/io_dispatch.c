/**
 * @file io_dispatch.c
 * @brief Центральный диспетчер IOCTL (аналог обработчика IRP_MJ_DEVICE_CONTROL).
 */
#include "io_dispatch.h"
#include "pl_ioctl.h"
#include "line_controller.h"
#include "drv_conveyor.h"
#include "drv_sensor.h"
#include "drv_actuator.h"
#include <string.h>

static bool g_ready;

pl_status_t io_dispatch_init(void)
{
    g_ready = true;
    return PL_OK;
}

void io_dispatch_shutdown(void)
{
    g_ready = false;
}

pl_status_t io_dispatch_device_control(uint32_t ioctl_code,
                                       const void *in_buffer, uint32_t in_size,
                                       void *out_buffer, uint32_t out_size,
                                       uint32_t *bytes_returned)
{
    if (!g_ready)
        return PL_NOT_INITIALIZED;

    if (bytes_returned)
        *bytes_returned = 0;

    switch (ioctl_code) {
    case PL_IOCTL_GET_LINE_STATE: {
        if (!out_buffer || out_size < sizeof(pl_line_state_t))
            return PL_BUFFER_TOO_SMALL;
        pl_status_t st = line_controller_get_state((pl_line_state_t *)out_buffer);
        if (st == PL_OK && bytes_returned)
            *bytes_returned = sizeof(pl_line_state_t);
        return st;
    }
    case PL_IOCTL_START_CONVEYOR:
        return line_controller_start();
    case PL_IOCTL_STOP_CONVEYOR:
        return line_controller_stop();
    case PL_IOCTL_SET_SPEED: {
        if (!in_buffer || in_size < sizeof(pl_ioctl_set_speed_t))
            return PL_INVALID_PARAM;
        const pl_ioctl_set_speed_t *sp = (const pl_ioctl_set_speed_t *)in_buffer;
        pl_device_t *dev = drv_conveyor_get_device();
        if (!dev || !dev->ops->write)
            return PL_NOT_INITIALIZED;
        return dev->ops->write(dev->context, &sp->speed_rpm, sizeof(sp->speed_rpm));
    }
    case PL_IOCTL_RESET_COUNTERS:
        return line_controller_reset_counters();
    case PL_IOCTL_ACTUATOR_EXTEND:
        return drv_actuator_extend();
    case PL_IOCTL_ACTUATOR_RETRACT:
        return drv_actuator_retract();
    case PL_IOCTL_INJECT_SENSOR: {
        if (!in_buffer || in_size < sizeof(pl_ioctl_inject_sensor_t))
            return PL_INVALID_PARAM;
        const pl_ioctl_inject_sensor_t *inj =
            (const pl_ioctl_inject_sensor_t *)in_buffer;
        return drv_sensor_inject(inj->sensor_id, inj->triggered);
    }
    default:
        return PL_NOT_SUPPORTED;
    }
}
