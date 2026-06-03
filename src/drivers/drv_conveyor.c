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
