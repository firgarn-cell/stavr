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
