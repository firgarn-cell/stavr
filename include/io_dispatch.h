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
