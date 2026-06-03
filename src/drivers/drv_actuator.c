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
