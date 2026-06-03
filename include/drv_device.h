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
