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
