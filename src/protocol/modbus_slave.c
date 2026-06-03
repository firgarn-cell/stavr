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
