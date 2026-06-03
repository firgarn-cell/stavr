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
