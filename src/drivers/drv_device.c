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
