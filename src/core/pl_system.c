/**
 * @file pl_system.c
 * @brief Инициализация подсистемы (аналог DriverEntry).
 */
#include "pl_system.h"
#include "drv_device.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "drv_conveyor.h"
#include "drv_sensor.h"
#include "drv_actuator.h"
#include "io_dispatch.h"
#include "line_controller.h"
#include "modbus_slave.h"

static void PL_CALL on_timer_tick(uint32_t tick_ms, void *context)
{
    (void)context;
    line_controller_tick(tick_ms);
}

pl_status_t pl_system_init(void)
{
    pl_status_t st;

    st = hal_gpio_init();
    if (st != PL_OK) return st;

    st = hal_timer_init();
    if (st != PL_OK) return st;

    st = drv_conveyor_register();
    if (st != PL_OK) return st;
    st = drv_sensor_register();
    if (st != PL_OK) return st;
    st = drv_actuator_register();
    if (st != PL_OK) return st;

    st = pl_device_start_all();
    if (st != PL_OK) return st;

    st = io_dispatch_init();
    if (st != PL_OK) return st;

    st = line_controller_init();
    if (st != PL_OK) return st;

    st = modbus_slave_init();
    if (st != PL_OK) return st;

    hal_timer_register_callback(on_timer_tick, NULL);
    hal_timer_start(50); /* 50 мс — период опроса линии */

    return PL_OK;
}

void pl_system_shutdown(void)
{
    hal_timer_stop();
    hal_timer_shutdown();
    line_controller_shutdown();
    io_dispatch_shutdown();
    modbus_slave_shutdown();
    pl_device_stop_all();
    hal_gpio_shutdown();
}
