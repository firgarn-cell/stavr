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
