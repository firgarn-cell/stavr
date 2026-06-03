# ПРИЛОЖЕНИЕ. Листинги модулей VPLD

Полные исходные тексты программного комплекса.


---

## Листинг: include/pl_types.h

`c
/**
 * @file pl_types.h
 * @brief Общие типы для подсистемы драйверов производственной линии (VPLD).
 */
#ifndef PL_TYPES_H
#define PL_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#ifdef _WIN32
#  define PL_CALL __cdecl
#else
#  define PL_CALL
#endif

/** Коды возврата драйверной подсистемы (аналог NTSTATUS в упрощённом виде). */
typedef enum pl_status {
    PL_OK              = 0,
    PL_INVALID_PARAM   = 1,
    PL_NOT_INITIALIZED = 2,
    PL_DEVICE_BUSY     = 3,
    PL_HARDWARE_FAULT  = 4,
    PL_TIMEOUT         = 5,
    PL_NOT_SUPPORTED   = 6,
    PL_BUFFER_TOO_SMALL= 7
} pl_status_t;

/** Идентификаторы устройств на шине производственной линии. */
typedef enum pl_device_id {
    PL_DEV_CONVEYOR_1 = 0,
    PL_DEV_SENSOR_IN  = 1,
    PL_DEV_SENSOR_OUT = 2,
    PL_DEV_ACTUATOR_1 = 3,
    PL_DEV_COUNT      = 4
} pl_device_id_t;

/** Состояние конвейера. */
typedef struct pl_conveyor_state {
    bool     running;
    uint16_t speed_rpm;      /**< Скорость, об/мин (0–3000). */
    uint32_t pulse_count;    /**< Импульсы энкодера. */
    bool     emergency_stop;
} pl_conveyor_state_t;

/** Состояние датчика. */
typedef struct pl_sensor_state {
    bool     triggered;
    uint16_t raw_adc;        /**< Сырое значение АЦП 0–4095. */
    uint32_t trigger_count;
} pl_sensor_state_t;

/** Состояние исполнительного механизма. */
typedef struct pl_actuator_state {
    bool     extended;
    bool     fault;
    uint16_t cycle_count;
} pl_actuator_state_t;

/** Агрегированное состояние линии. */
typedef struct pl_line_state {
    pl_conveyor_state_t conveyor;
    pl_sensor_state_t   sensor_in;
    pl_sensor_state_t   sensor_out;
    pl_actuator_state_t actuator;
    uint32_t            parts_processed;
    uint32_t            fault_events;
} pl_line_state_t;

#endif /* PL_TYPES_H */
`


---

## Листинг: include/pl_ioctl.h

`c
/**
 * @file pl_ioctl.h
 * @brief Коды управляющих запросов (IOCTL) виртуального устройства линии.
 *
 * Моделирует интерфейс DeviceIoControl / IRP_MJ_DEVICE_CONTROL
 * для учебной реализации драйверного стека в пользовательском режиме.
 */
#ifndef PL_IOCTL_H
#define PL_IOCTL_H

#include <stdint.h>
#include "pl_types.h"

#define PL_DEVICE_TYPE 0x8000u

#define PL_CTL_CODE(func, access, method) \
    ((PL_DEVICE_TYPE << 16) | ((access) << 14) | ((func) << 2) | (method))

#define PL_IOCTL_GET_LINE_STATE   PL_CTL_CODE(0x800, 0, 0)
#define PL_IOCTL_START_CONVEYOR   PL_CTL_CODE(0x801, 0, 0)
#define PL_IOCTL_STOP_CONVEYOR    PL_CTL_CODE(0x802, 0, 0)
#define PL_IOCTL_SET_SPEED        PL_CTL_CODE(0x803, 0, 1)
#define PL_IOCTL_RESET_COUNTERS   PL_CTL_CODE(0x804, 0, 0)
#define PL_IOCTL_ACTUATOR_EXTEND  PL_CTL_CODE(0x805, 0, 0)
#define PL_IOCTL_ACTUATOR_RETRACT PL_CTL_CODE(0x806, 0, 0)
#define PL_IOCTL_INJECT_SENSOR    PL_CTL_CODE(0x807, 0, 1)

/** Буфер ввода для PL_IOCTL_SET_SPEED. */
typedef struct pl_ioctl_set_speed {
    uint16_t speed_rpm;
} pl_ioctl_set_speed_t;

/** Буфер ввода для PL_IOCTL_INJECT_SENSOR (тест/эмуляция). */
typedef struct pl_ioctl_inject_sensor {
    pl_device_id_t sensor_id;
    bool           triggered;
} pl_ioctl_inject_sensor_t;

#endif /* PL_IOCTL_H */
`


---

## Листинг: include/hal_gpio.h

`c
/**
 * @file hal_gpio.h
 * @brief Аппаратно-независимый слой GPIO (эмуляция портов микроконтроллера/ПЛК).
 */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>
#include <stdbool.h>
#include "pl_types.h"

#define HAL_GPIO_PORT_COUNT 2
#define HAL_GPIO_PIN_COUNT  16

pl_status_t hal_gpio_init(void);
void        hal_gpio_shutdown(void);

pl_status_t hal_gpio_set_pin(uint8_t port, uint8_t pin, bool level);
pl_status_t hal_gpio_get_pin(uint8_t port, uint8_t pin, bool *level);
pl_status_t hal_gpio_toggle_pin(uint8_t port, uint8_t pin);

#endif /* HAL_GPIO_H */
`


---

## Листинг: include/hal_timer.h

`c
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
`


---

## Листинг: include/drv_device.h

`c
/**
 * @file drv_device.h
 * @brief Базовый интерфейс драйвера устройства (vtable, аналог DRIVER_OBJECT).
 */
#ifndef DRV_DEVICE_H
#define DRV_DEVICE_H

#include "pl_types.h"

typedef struct pl_device_ops {
    pl_status_t (*init)(void *ctx);
    void        (*shutdown)(void *ctx);
    pl_status_t (*read)(void *ctx, void *buffer, uint32_t size, uint32_t *out_size);
    pl_status_t (*write)(void *ctx, const void *buffer, uint32_t size);
    pl_status_t (*ioctl)(void *ctx, uint32_t code, const void *in_buf, uint32_t in_len,
                         void *out_buf, uint32_t out_len, uint32_t *out_written);
} pl_device_ops_t;

typedef struct pl_device {
    pl_device_id_t    id;
    const char       *name;
    const pl_device_ops_t *ops;
    void             *context;
    bool              started;
} pl_device_t;

pl_status_t pl_device_register(pl_device_t *dev);
pl_device_t *pl_device_find(pl_device_id_t id);
pl_status_t pl_device_start_all(void);
void        pl_device_stop_all(void);

#endif /* DRV_DEVICE_H */
`


---

## Листинг: include/drv_conveyor.h

`c
#ifndef DRV_CONVEYOR_H
#define DRV_CONVEYOR_H

#include "drv_device.h"

pl_device_t *drv_conveyor_get_device(void);
pl_status_t  drv_conveyor_get_state(pl_conveyor_state_t *state);
pl_status_t  drv_conveyor_register(void);
void         drv_conveyor_tick(uint32_t dt_ms);

#endif
`


---

## Листинг: include/drv_sensor.h

`c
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
`


---

## Листинг: include/drv_actuator.h

`c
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
`


---

## Листинг: include/io_dispatch.h

`c
/**
 * @file io_dispatch.h
 * @brief Диспетчер I/O-запросов (модель IRP / DeviceIoControl).
 */
#ifndef IO_DISPATCH_H
#define IO_DISPATCH_H

#include <stdint.h>
#include "pl_types.h"

pl_status_t io_dispatch_init(void);
void        io_dispatch_shutdown(void);

pl_status_t io_dispatch_device_control(uint32_t ioctl_code,
                                       const void *in_buffer, uint32_t in_size,
                                       void *out_buffer, uint32_t out_size,
                                       uint32_t *bytes_returned);

#endif
`


---

## Листинг: include/modbus_slave.h

`c
/**
 * @file modbus_slave.h
 * @brief Эмуляция протокола Modbus RTU (slave) для интеграции с ПЛК/SCADA.
 */
#ifndef MODBUS_SLAVE_H
#define MODBUS_SLAVE_H

#include <stdint.h>
#include "pl_types.h"

#define MODBUS_SLAVE_ADDRESS 1
#define MODBUS_REG_HOLDING_COUNT 32

pl_status_t modbus_slave_init(void);
void        modbus_slave_shutdown(void);

/** Обработка кадра RTU; возвращает длину ответа или 0 при ошибке. */
uint16_t modbus_slave_process_request(const uint8_t *request, uint16_t req_len,
                                      uint8_t *response, uint16_t resp_max);

void modbus_slave_sync_registers(const pl_line_state_t *line);

#endif
`


---

## Листинг: include/line_controller.h

`c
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
`


---

## Листинг: include/pl_system.h

`c
#ifndef PL_SYSTEM_H
#define PL_SYSTEM_H

#include "pl_types.h"

pl_status_t pl_system_init(void);
void        pl_system_shutdown(void);

#endif
`


---

## Листинг: src/hal/hal_gpio.c

`c
/**
 * @file hal_gpio.c
 * @brief Эмуляция GPIO-портов (двухпортовый контроллер линии).
 */
#include "hal_gpio.h"
#include <string.h>

static uint16_t g_ports[HAL_GPIO_PORT_COUNT];
static bool     g_initialized;

pl_status_t hal_gpio_init(void)
{
    memset(g_ports, 0, sizeof(g_ports));
    g_initialized = true;
    return PL_OK;
}

void hal_gpio_shutdown(void)
{
    g_initialized = false;
}

pl_status_t hal_gpio_set_pin(uint8_t port, uint8_t pin, bool level)
{
    if (!g_initialized || port >= HAL_GPIO_PORT_COUNT || pin >= HAL_GPIO_PIN_COUNT)
        return PL_INVALID_PARAM;

    uint16_t mask = (uint16_t)(1u << pin);
    if (level)
        g_ports[port] |= mask;
    else
        g_ports[port] &= (uint16_t)~mask;
    return PL_OK;
}

pl_status_t hal_gpio_get_pin(uint8_t port, uint8_t pin, bool *level)
{
    if (!level || !g_initialized || port >= HAL_GPIO_PORT_COUNT || pin >= HAL_GPIO_PIN_COUNT)
        return PL_INVALID_PARAM;

    *level = (g_ports[port] & (uint16_t)(1u << pin)) != 0;
    return PL_OK;
}

pl_status_t hal_gpio_toggle_pin(uint8_t port, uint8_t pin)
{
    bool level;
    pl_status_t st = hal_gpio_get_pin(port, pin, &level);
    if (st != PL_OK)
        return st;
    return hal_gpio_set_pin(port, pin, !level);
}
`


---

## Листинг: src/hal/hal_timer.c

`c
/**
 * @file hal_timer.c
 * @brief Программный таймер с опросом из главного цикла.
 */
#include "hal_timer.h"

#ifdef _WIN32
#  include <windows.h>
#else
#  include <time.h>
#endif

static bool           g_initialized;
static bool           g_running;
static uint32_t       g_period_ms;
static uint32_t       g_accum_ms;
static uint32_t       g_tick_count;
static hal_timer_cb_t g_callback;
static void          *g_cb_context;

#ifdef _WIN32
static uint32_t hal_now_ms(void)
{
    return (uint32_t)GetTickCount();
}
#else
static uint32_t hal_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}
#endif

static uint32_t g_last_ms;

pl_status_t hal_timer_init(void)
{
    g_initialized = false;
    g_running     = false;
    g_callback    = NULL;
    g_tick_count  = 0;
    g_last_ms     = hal_now_ms();
    g_initialized = true;
    return PL_OK;
}

void hal_timer_shutdown(void)
{
    g_running     = false;
    g_initialized = false;
    g_callback    = NULL;
}

pl_status_t hal_timer_register_callback(hal_timer_cb_t cb, void *context)
{
    if (!g_initialized || !cb)
        return PL_INVALID_PARAM;
    g_callback   = cb;
    g_cb_context = context;
    return PL_OK;
}

pl_status_t hal_timer_start(uint32_t period_ms)
{
    if (!g_initialized || period_ms == 0)
        return PL_INVALID_PARAM;
    g_period_ms = period_ms;
    g_accum_ms  = 0;
    g_running   = true;
    return PL_OK;
}

void hal_timer_stop(void)
{
    g_running = false;
}

uint32_t hal_timer_get_ticks(void)
{
    return g_tick_count;
}

void hal_timer_poll(void)
{
    if (!g_initialized || !g_running)
        return;

    uint32_t now = hal_now_ms();
    uint32_t delta = now - g_last_ms;
    g_last_ms = now;

    g_accum_ms += delta;
    while (g_accum_ms >= g_period_ms) {
        g_accum_ms -= g_period_ms;
        g_tick_count++;
        if (g_callback)
            g_callback(g_period_ms, g_cb_context);
    }
}
`


---

## Листинг: src/drivers/drv_device.c

`c
/**
 * @file drv_device.c
 * @brief Реестр драйверов устройств линии.
 */
#include "drv_device.h"
#include <string.h>

#define PL_MAX_DEVICES PL_DEV_COUNT

static pl_device_t *g_registry[PL_MAX_DEVICES];
static int g_count;

pl_status_t pl_device_register(pl_device_t *dev)
{
    if (!dev || !dev->ops || dev->id >= PL_DEV_COUNT)
        return PL_INVALID_PARAM;

    if (g_registry[dev->id] != NULL)
        return PL_DEVICE_BUSY;

    g_registry[dev->id] = dev;
    if ((int)dev->id >= g_count)
        g_count = (int)dev->id + 1;
    return PL_OK;
}

pl_device_t *pl_device_find(pl_device_id_t id)
{
    if (id >= PL_DEV_COUNT)
        return NULL;
    return g_registry[id];
}

pl_status_t pl_device_start_all(void)
{
    for (int i = 0; i < g_count; i++) {
        pl_device_t *d = g_registry[i];
        if (!d || !d->ops->init)
            continue;
        pl_status_t st = d->ops->init(d->context);
        if (st != PL_OK)
            return st;
        d->started = true;
    }
    return PL_OK;
}

void pl_device_stop_all(void)
{
    for (int i = g_count - 1; i >= 0; i--) {
        pl_device_t *d = g_registry[i];
        if (!d || !d->started)
            continue;
        if (d->ops->shutdown)
            d->ops->shutdown(d->context);
        d->started = false;
    }
}
`


---

## Листинг: src/drivers/drv_conveyor.c

`c
/**
 * @file drv_conveyor.c
 * @brief Драйвер привода конвейера (ШИМ/энкодер через GPIO HAL).
 */
#include "drv_conveyor.h"
#include "hal_gpio.h"
#include <string.h>

#define CONV_PORT       0
#define CONV_PIN_RUN    0
#define CONV_PIN_ENC    1

typedef struct conv_context {
    pl_conveyor_state_t state;
} conv_context_t;

static conv_context_t g_ctx;
static pl_device_t    g_device;

static pl_status_t conv_init(void *ctx)
{
    conv_context_t *c = (conv_context_t *)ctx;
    memset(&c->state, 0, sizeof(c->state));
    hal_gpio_set_pin(CONV_PORT, CONV_PIN_RUN, false);
    return PL_OK;
}

static void conv_shutdown(void *ctx)
{
    conv_context_t *c = (conv_context_t *)ctx;
    c->state.running = false;
    c->state.speed_rpm = 0;
    hal_gpio_set_pin(CONV_PORT, CONV_PIN_RUN, false);
}

static pl_status_t conv_read(void *ctx, void *buffer, uint32_t size, uint32_t *out_size)
{
    if (!buffer || size < sizeof(pl_conveyor_state_t))
        return PL_BUFFER_TOO_SMALL;
    conv_context_t *c = (conv_context_t *)ctx;
    memcpy(buffer, &c->state, sizeof(pl_conveyor_state_t));
    if (out_size)
        *out_size = sizeof(pl_conveyor_state_t);
    return PL_OK;
}

static pl_status_t conv_write(void *ctx, const void *buffer, uint32_t size)
{
    if (!buffer || size < sizeof(uint16_t))
        return PL_INVALID_PARAM;
    conv_context_t *c = (conv_context_t *)ctx;
    const uint16_t *rpm = (const uint16_t *)buffer;
    if (*rpm > 3000)
        return PL_INVALID_PARAM;
    c->state.speed_rpm = *rpm;
    return PL_OK;
}

static pl_status_t conv_ioctl(void *ctx, uint32_t code, const void *in_buf, uint32_t in_len,
                              void *out_buf, uint32_t out_len, uint32_t *out_written)
{
    (void)in_buf;
    (void)in_len;
    (void)out_buf;
    (void)out_len;
    (void)out_written;
    (void)code;
    conv_context_t *c = (conv_context_t *)ctx;

    switch (code) {
    case 1: /* start */
        if (c->state.emergency_stop)
            return PL_HARDWARE_FAULT;
        c->state.running = true;
        hal_gpio_set_pin(CONV_PORT, CONV_PIN_RUN, true);
        return PL_OK;
    case 2: /* stop */
        c->state.running = false;
        hal_gpio_set_pin(CONV_PORT, CONV_PIN_RUN, false);
        return PL_OK;
    case 3: /* e-stop */
        c->state.emergency_stop = true;
        c->state.running = false;
        hal_gpio_set_pin(CONV_PORT, CONV_PIN_RUN, false);
        return PL_OK;
    case 4: /* reset e-stop */
        c->state.emergency_stop = false;
        return PL_OK;
    default:
        return PL_NOT_SUPPORTED;
    }
}

/** Вызывается контроллером линии на каждом тике. */
void drv_conveyor_on_tick(conv_context_t *c, uint32_t dt_ms)
{
    if (!c->state.running || c->state.speed_rpm == 0)
        return;

    /* Импульсы энкодера: пропорционально скорости (упрощённая модель). */
    uint32_t pulses = (uint32_t)c->state.speed_rpm * dt_ms / 60000u;
    if (pulses == 0 && dt_ms > 0)
        pulses = 1;
    c->state.pulse_count += pulses;

    if (pulses & 1u)
        hal_gpio_toggle_pin(CONV_PORT, CONV_PIN_ENC);
}

static const pl_device_ops_t g_ops = {
    .init     = conv_init,
    .shutdown = conv_shutdown,
    .read     = conv_read,
    .write    = conv_write,
    .ioctl    = conv_ioctl,
};

pl_device_t *drv_conveyor_get_device(void)
{
    return &g_device;
}

pl_status_t drv_conveyor_get_state(pl_conveyor_state_t *state)
{
    if (!state)
        return PL_INVALID_PARAM;
    *state = g_ctx.state;
    return PL_OK;
}

pl_status_t drv_conveyor_register(void)
{
    g_device.id      = PL_DEV_CONVEYOR_1;
    g_device.name    = "ConveyorDriver";
    g_device.ops     = &g_ops;
    g_device.context = &g_ctx;
    g_device.started = false;
    return pl_device_register(&g_device);
}

void drv_conveyor_tick(uint32_t dt_ms)
{
    drv_conveyor_on_tick(&g_ctx, dt_ms);
}
`


---

## Листинг: src/drivers/drv_sensor.c

`c
/**
 * @file drv_sensor.c
 * @brief Драйвер оптических датчиков входа/выхода зоны обработки.
 */
#include "drv_sensor.h"
#include "hal_gpio.h"
#include <string.h>

#define SENS_PORT_IN   1
#define SENS_PIN_IN    0
#define SENS_PORT_OUT  1
#define SENS_PIN_OUT   1

typedef struct sensor_context {
    pl_device_id_t      id;
    uint8_t             port;
    uint8_t             pin;
    pl_sensor_state_t   state;
} sensor_context_t;

static sensor_context_t g_in_ctx;
static sensor_context_t g_out_ctx;
static pl_device_t      g_in_dev;
static pl_device_t      g_out_dev;

static void sensor_update_gpio(sensor_context_t *s)
{
    hal_gpio_set_pin(s->port, s->pin, s->state.triggered);
    if (s->state.triggered)
        s->state.raw_adc = 3800;
    else
        s->state.raw_adc = 120;
}

static pl_status_t sensor_init(void *ctx)
{
    sensor_context_t *s = (sensor_context_t *)ctx;
    memset(&s->state, 0, sizeof(s->state));
    sensor_update_gpio(s);
    return PL_OK;
}

static void sensor_shutdown(void *ctx)
{
    sensor_context_t *s = (sensor_context_t *)ctx;
    s->state.triggered = false;
    sensor_update_gpio(s);
}

static pl_status_t sensor_read(void *ctx, void *buffer, uint32_t size, uint32_t *out_size)
{
    if (!buffer || size < sizeof(pl_sensor_state_t))
        return PL_BUFFER_TOO_SMALL;
    sensor_context_t *s = (sensor_context_t *)ctx;
    memcpy(buffer, &s->state, sizeof(pl_sensor_state_t));
    if (out_size)
        *out_size = sizeof(pl_sensor_state_t);
    return PL_OK;
}

static pl_status_t sensor_write(void *ctx, const void *buffer, uint32_t size)
{
    if (!buffer || size < sizeof(bool))
        return PL_INVALID_PARAM;
    sensor_context_t *s = (sensor_context_t *)ctx;
    bool trig = *(const bool *)buffer;
    if (trig && !s->state.triggered)
        s->state.trigger_count++;
    s->state.triggered = trig;
    sensor_update_gpio(s);
    return PL_OK;
}

static pl_status_t sensor_ioctl(void *ctx, uint32_t code, const void *in_buf, uint32_t in_len,
                                void *out_buf, uint32_t out_len, uint32_t *out_written)
{
    (void)code;
    (void)in_buf;
    (void)in_len;
    (void)out_buf;
    (void)out_len;
    (void)out_written;
    (void)ctx;
    return PL_NOT_SUPPORTED;
}

static const pl_device_ops_t g_sensor_ops = {
    .init     = sensor_init,
    .shutdown = sensor_shutdown,
    .read     = sensor_read,
    .write    = sensor_write,
    .ioctl    = sensor_ioctl,
};

static pl_status_t sensor_register_one(pl_device_t *dev, sensor_context_t *ctx,
                                       pl_device_id_t id, uint8_t port, uint8_t pin,
                                       const char *name)
{
    ctx->id   = id;
    ctx->port = port;
    ctx->pin  = pin;
    dev->id      = id;
    dev->name    = name;
    dev->ops     = &g_sensor_ops;
    dev->context = ctx;
    dev->started = false;
    return pl_device_register(dev);
}

pl_device_t *drv_sensor_get_device_in(void)  { return &g_in_dev; }
pl_device_t *drv_sensor_get_device_out(void) { return &g_out_dev; }

pl_status_t drv_sensor_register(void)
{
    pl_status_t st = sensor_register_one(&g_in_dev, &g_in_ctx,
        PL_DEV_SENSOR_IN, SENS_PORT_IN, SENS_PIN_IN, "SensorInDriver");
    if (st != PL_OK) return st;
    return sensor_register_one(&g_out_dev, &g_out_ctx,
        PL_DEV_SENSOR_OUT, SENS_PORT_OUT, SENS_PIN_OUT, "SensorOutDriver");
}

pl_status_t drv_sensor_inject(pl_device_id_t id, bool triggered)
{
    sensor_context_t *s = NULL;
    if (id == PL_DEV_SENSOR_IN)
        s = &g_in_ctx;
    else if (id == PL_DEV_SENSOR_OUT)
        s = &g_out_ctx;
    else
        return PL_INVALID_PARAM;

    pl_device_t *dev = pl_device_find(id);
    if (!dev || !dev->ops->write)
        return PL_NOT_INITIALIZED;
    return dev->ops->write(dev->context, &triggered, sizeof(triggered));
}

bool drv_sensor_is_triggered(pl_device_id_t id)
{
    if (id == PL_DEV_SENSOR_IN)
        return g_in_ctx.state.triggered;
    if (id == PL_DEV_SENSOR_OUT)
        return g_out_ctx.state.triggered;
    return false;
}

void drv_sensor_fill_line_state(pl_line_state_t *line)
{
    line->sensor_in  = g_in_ctx.state;
    line->sensor_out = g_out_ctx.state;
}
`


---

## Листинг: src/drivers/drv_actuator.c

`c
/**
 * @file drv_actuator.c
 * @brief Драйвер пневмоцилиндра (сортировка/отбраковка на линии).
 */
#include "drv_actuator.h"
#include "hal_gpio.h"
#include <string.h>

#define ACT_PORT      0
#define ACT_PIN_EXT   2
#define ACT_PIN_RET   3

typedef struct act_context {
    pl_actuator_state_t state;
} act_context_t;

static act_context_t g_ctx;
static pl_device_t   g_device;

static pl_status_t act_init(void *ctx)
{
    act_context_t *a = (act_context_t *)ctx;
    memset(&a->state, 0, sizeof(a->state));
    hal_gpio_set_pin(ACT_PORT, ACT_PIN_EXT, false);
    hal_gpio_set_pin(ACT_PORT, ACT_PIN_RET, true);
    return PL_OK;
}

static void act_shutdown(void *ctx)
{
    act_context_t *a = (act_context_t *)ctx;
    a->state.extended = false;
    hal_gpio_set_pin(ACT_PORT, ACT_PIN_EXT, false);
    hal_gpio_set_pin(ACT_PORT, ACT_PIN_RET, true);
}

static pl_status_t act_read(void *ctx, void *buffer, uint32_t size, uint32_t *out_size)
{
    if (!buffer || size < sizeof(pl_actuator_state_t))
        return PL_BUFFER_TOO_SMALL;
    act_context_t *a = (act_context_t *)ctx;
    memcpy(buffer, &a->state, sizeof(pl_actuator_state_t));
    if (out_size)
        *out_size = sizeof(pl_actuator_state_t);
    return PL_OK;
}

static pl_status_t act_write(void *ctx, const void *buffer, uint32_t size)
{
    if (!buffer || size < sizeof(bool))
        return PL_INVALID_PARAM;
    act_context_t *a = (act_context_t *)ctx;
    if (a->state.fault)
        return PL_HARDWARE_FAULT;

    bool extend = *(const bool *)buffer;
    a->state.extended = extend;
    hal_gpio_set_pin(ACT_PORT, ACT_PIN_EXT, extend);
    hal_gpio_set_pin(ACT_PORT, ACT_PIN_RET, !extend);
    if (extend)
        a->state.cycle_count++;
    return PL_OK;
}

static pl_status_t act_ioctl(void *ctx, uint32_t code, const void *in_buf, uint32_t in_len,
                             void *out_buf, uint32_t out_len, uint32_t *out_written)
{
    (void)in_buf;
    (void)in_len;
    (void)out_buf;
    (void)out_len;
    (void)out_written;
    act_context_t *a = (act_context_t *)ctx;

    if (code == 10) { /* clear fault */
        a->state.fault = false;
        return PL_OK;
    }
    return PL_NOT_SUPPORTED;
}

static const pl_device_ops_t g_ops = {
    .init     = act_init,
    .shutdown = act_shutdown,
    .read     = act_read,
    .write    = act_write,
    .ioctl    = act_ioctl,
};

pl_device_t *drv_actuator_get_device(void) { return &g_device; }

pl_status_t drv_actuator_get_state(pl_actuator_state_t *state)
{
    if (!state) return PL_INVALID_PARAM;
    *state = g_ctx.state;
    return PL_OK;
}

pl_status_t drv_actuator_register(void)
{
    g_device.id      = PL_DEV_ACTUATOR_1;
    g_device.name    = "ActuatorDriver";
    g_device.ops     = &g_ops;
    g_device.context = &g_ctx;
    g_device.started = false;
    return pl_device_register(&g_device);
}

pl_status_t drv_actuator_extend(void)
{
    bool v = true;
    return g_ops.write(&g_ctx, &v, sizeof(v));
}

pl_status_t drv_actuator_retract(void)
{
    bool v = false;
    return g_ops.write(&g_ctx, &v, sizeof(v));
}

void drv_actuator_fill_line_state(pl_actuator_state_t *dst)
{
    *dst = g_ctx.state;
}
`


---

## Листинг: src/core/pl_system.c

`c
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
`


---

## Листинг: src/core/io_dispatch.c

`c
/**
 * @file io_dispatch.c
 * @brief Центральный диспетчер IOCTL (аналог обработчика IRP_MJ_DEVICE_CONTROL).
 */
#include "io_dispatch.h"
#include "pl_ioctl.h"
#include "line_controller.h"
#include "drv_conveyor.h"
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
`


---

## Листинг: src/core/line_controller.c

`c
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

    pl_status_t st = dev->ops->ioctl(dev->context, 1, NULL, 0, NULL, 0, NULL);
    if (st == PL_OK) {
        g_fsm = LINE_RUNNING;
        if (g_line.conveyor.speed_rpm == 0)
            g_line.conveyor.speed_rpm = 600;
        dev->ops->write(dev->context, &g_line.conveyor.speed_rpm,
                        sizeof(g_line.conveyor.speed_rpm));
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
`


---

## Листинг: src/protocol/modbus_slave.c

`c
/**
 * @file modbus_slave.c
 * @brief Упрощённый Modbus RTU slave (функции 0x03, 0x06).
 */
#include "modbus_slave.h"
#include <string.h>

static uint16_t g_holding[MODBUS_REG_HOLDING_COUNT];
static bool     g_init;

/* Карта регистров holding:
 * 0 — скорость конвейера (RPM)
 * 1 — флаги: bit0 run, bit1 e-stop, bit2 sensor_in, bit3 sensor_out, bit4 actuator
 * 2 — младшее слово счётчика деталей
 * 3 — старшее слово счётчика деталей
 * 4 — счётчик аварий
 */

static uint16_t crc16_modbus(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 1)
                crc = (uint16_t)((crc >> 1) ^ 0xA001);
            else
                crc >>= 1;
        }
    }
    return crc;
}

pl_status_t modbus_slave_init(void)
{
    memset(g_holding, 0, sizeof(g_holding));
    g_init = true;
    return PL_OK;
}

void modbus_slave_shutdown(void)
{
    g_init = false;
}

void modbus_slave_sync_registers(const pl_line_state_t *line)
{
    if (!line || !g_init) return;

    g_holding[0] = line->conveyor.speed_rpm;
    uint16_t flags = 0;
    if (line->conveyor.running)        flags |= 0x0001;
    if (line->conveyor.emergency_stop) flags |= 0x0002;
    if (line->sensor_in.triggered)     flags |= 0x0004;
    if (line->sensor_out.triggered)    flags |= 0x0008;
    if (line->actuator.extended)       flags |= 0x0010;
    g_holding[1] = flags;
    g_holding[2] = (uint16_t)(line->parts_processed & 0xFFFF);
    g_holding[3] = (uint16_t)(line->parts_processed >> 16);
    g_holding[4] = (uint16_t)line->fault_events;
}

static uint16_t build_exception(uint8_t addr, uint8_t func, uint8_t ex_code,
                                uint8_t *resp)
{
    resp[0] = addr;
    resp[1] = (uint8_t)(func | 0x80);
    resp[2] = ex_code;
    uint16_t crc = crc16_modbus(resp, 3);
    resp[3] = (uint8_t)(crc & 0xFF);
    resp[4] = (uint8_t)(crc >> 8);
    return 5;
}

uint16_t modbus_slave_process_request(const uint8_t *request, uint16_t req_len,
                                      uint8_t *response, uint16_t resp_max)
{
    if (!g_init || !request || !response || req_len < 4)
        return 0;

    uint8_t addr = request[0];
    if (addr != MODBUS_SLAVE_ADDRESS && addr != 0)
        return 0;

    uint16_t rx_crc = (uint16_t)request[req_len - 2] | ((uint16_t)request[req_len - 1] << 8);
    if (crc16_modbus(request, (uint16_t)(req_len - 2)) != rx_crc)
        return 0;

    uint8_t func = request[1];

    if (func == 0x03 && req_len >= 8) {
        uint16_t start = (uint16_t)((request[2] << 8) | request[3]);
        uint16_t count = (uint16_t)((request[4] << 8) | request[5]);
        if (start + count > MODBUS_REG_HOLDING_COUNT)
            return build_exception(addr, func, 0x02, response);

        uint8_t byte_count = (uint8_t)(count * 2);
        if (resp_max < (uint16_t)(5 + byte_count))
            return 0;

        response[0] = addr;
        response[1] = func;
        response[2] = byte_count;
        for (uint16_t i = 0; i < count; i++) {
            uint16_t v = g_holding[start + i];
            response[3 + i * 2]     = (uint8_t)(v >> 8);
            response[3 + i * 2 + 1] = (uint8_t)(v & 0xFF);
        }
        uint16_t len = (uint16_t)(3 + byte_count);
        uint16_t crc = crc16_modbus(response, len);
        response[len]     = (uint8_t)(crc & 0xFF);
        response[len + 1] = (uint8_t)(crc >> 8);
        return (uint16_t)(len + 2);
    }

    if (func == 0x06 && req_len >= 8) {
        uint16_t reg   = (uint16_t)((request[2] << 8) | request[3]);
        uint16_t value = (uint16_t)((request[4] << 8) | request[5]);
        if (reg >= MODBUS_REG_HOLDING_COUNT)
            return build_exception(addr, func, 0x02, response);

        g_holding[reg] = value;
        memcpy(response, request, 6);
        uint16_t crc = crc16_modbus(response, 6);
        response[6] = (uint8_t)(crc & 0xFF);
        response[7] = (uint8_t)(crc >> 8);
        return 8;
    }

    return build_exception(addr, func, 0x01, response);
}

uint16_t modbus_slave_get_holding(uint16_t index)
{
    if (index >= MODBUS_REG_HOLDING_COUNT) return 0;
    return g_holding[index];
}
`


---

## Листинг: src/app/main.c

`c
/**
 * @file main.c
 * @brief Демонстрационное приложение управления виртуальной производственной линией.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pl_system.h"
#include "pl_ioctl.h"
#include "io_dispatch.h"
#include "hal_timer.h"
#include "modbus_slave.h"

#ifdef _WIN32
#  include <windows.h>
#  define pl_sleep_ms(ms) Sleep(ms)
#else
#  include <unistd.h>
#  define pl_sleep_ms(ms) usleep((ms) * 1000)
#endif

static const char *status_str(pl_status_t st)
{
    switch (st) {
    case PL_OK: return "OK";
    case PL_INVALID_PARAM: return "INVALID_PARAM";
    case PL_NOT_INITIALIZED: return "NOT_INITIALIZED";
    case PL_DEVICE_BUSY: return "DEVICE_BUSY";
    case PL_HARDWARE_FAULT: return "HARDWARE_FAULT";
    case PL_TIMEOUT: return "TIMEOUT";
    case PL_NOT_SUPPORTED: return "NOT_SUPPORTED";
    case PL_BUFFER_TOO_SMALL: return "BUFFER_TOO_SMALL";
    default: return "?";
    }
}

static void print_line_state(const pl_line_state_t *s)
{
    printf("  Конвейер: %s, %u RPM, импульсы=%u, E-STOP=%s\n",
           s->conveyor.running ? "РАБОТА" : "СТОП",
           s->conveyor.speed_rpm,
           s->conveyor.pulse_count,
           s->conveyor.emergency_stop ? "ДА" : "нет");
    printf("  Датчик IN:  %s (ADC=%u, cnt=%u)\n",
           s->sensor_in.triggered ? "СРАБОТАЛ" : "---",
           s->sensor_in.raw_adc, s->sensor_in.trigger_count);
    printf("  Датчик OUT: %s (ADC=%u, cnt=%u)\n",
           s->sensor_out.triggered ? "СРАБОТАЛ" : "---",
           s->sensor_out.raw_adc, s->sensor_out.trigger_count);
    printf("  Привод:     %s, циклов=%u, авария=%s\n",
           s->actuator.extended ? "ВЫДВИНУТ" : "ВТЯНУТ",
           s->actuator.cycle_count,
           s->actuator.fault ? "ДА" : "нет");
    printf("  Деталей обработано: %u, событий аварий: %u\n",
           s->parts_processed, s->fault_events);
}

static pl_status_t ioctl_call(uint32_t code, const void *in, uint32_t in_sz,
                              void *out, uint32_t out_sz, uint32_t *ret)
{
    return io_dispatch_device_control(code, in, in_sz, out, out_sz, ret);
}

/** Симуляция прохождения детали по линии (тест без реального железа). */
static void simulate_part_cycle(void)
{
    pl_ioctl_inject_sensor_t inj;
    uint32_t br = 0;

    printf("\n--- Симуляция цикла детали ---\n");

    inj.sensor_id = PL_DEV_SENSOR_IN;
    inj.triggered = true;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);
    for (int i = 0; i < 30; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }
    inj.triggered = false;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);

    for (int i = 0; i < 40; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }

    inj.sensor_id = PL_DEV_SENSOR_OUT;
    inj.triggered = true;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);
    for (int i = 0; i < 20; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }
    inj.triggered = false;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);

    for (int i = 0; i < 10; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }
}

static uint16_t modbus_crc(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++)
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    return crc;
}

static void demo_modbus_read(void)
{
    uint8_t req[8];
    req[0] = 0x01;
    req[1] = 0x03;
    req[2] = 0x00;
    req[3] = 0x00;
    req[4] = 0x00;
    req[5] = 0x05;
    uint16_t crc = modbus_crc(req, 6);
    req[6] = (uint8_t)(crc & 0xFF);
    req[7] = (uint8_t)(crc >> 8);

    uint8_t resp[64];
    uint16_t len = modbus_slave_process_request(req, sizeof(req), resp, sizeof(resp));
    printf("\n--- Modbus RTU (чтение 5 регистров) ---\n");
    printf("  Ответ (%u байт):", len);
    for (uint16_t i = 0; i < len; i++)
        printf(" %02X", resp[i]);
    printf("\n");
}

int main(void)
{
    printf("====================================================\n");
    printf("  VPLD — Virtual Production Line Drivers\n");
    printf("  Дипломный проект: драйверы оборудования линии\n");
    printf("====================================================\n\n");

    pl_status_t st = pl_system_init();
    if (st != PL_OK) {
        printf("Ошибка инициализации: %s\n", status_str(st));
        return 1;
    }
    printf("Подсистема инициализирована.\n");

    pl_ioctl_set_speed_t speed = { .speed_rpm = 900 };
    uint32_t br = 0;
    st = ioctl_call(PL_IOCTL_SET_SPEED, &speed, sizeof(speed), NULL, 0, &br);
    printf("Установка скорости 900 RPM: %s\n", status_str(st));

    st = ioctl_call(PL_IOCTL_START_CONVEYOR, NULL, 0, NULL, 0, &br);
    printf("Старт конвейера: %s\n", status_str(st));

    pl_line_state_t line;
    st = ioctl_call(PL_IOCTL_GET_LINE_STATE, NULL, 0, &line, sizeof(line), &br);
    if (st == PL_OK)
        print_line_state(&line);

    simulate_part_cycle();

    st = ioctl_call(PL_IOCTL_GET_LINE_STATE, NULL, 0, &line, sizeof(line), &br);
    if (st == PL_OK) {
        printf("\n--- Состояние после цикла ---\n");
        print_line_state(&line);
    }

    demo_modbus_read();

    ioctl_call(PL_IOCTL_STOP_CONVEYOR, NULL, 0, NULL, 0, &br);
    printf("\nКонвейер остановлен.\n");

    pl_system_shutdown();
    printf("Завершение работы.\n");
    return 0;
}
`

