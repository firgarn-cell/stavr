/**
 * @file main.c
 * @brief Демонстрационное приложение управления виртуальной производственной линией.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pl_system.h"
#include "pl_ioctl.h"
#include "pl_console.h"
#include "io_dispatch.h"
#include "hal_timer.h"
#include "modbus_slave.h"

#ifdef _WIN32
#  include <windows.h>
#  define pl_sleep_ms(ms) Sleep(ms)
#else
#  include <unistd.h>
#  define pl_sleep_ms(ms) usleep((ms) * 1000)
#endif

static const char *status_str(pl_status_t st)
{
    switch (st) {
    case PL_OK: return "OK";
    case PL_INVALID_PARAM: return "INVALID_PARAM";
    case PL_NOT_INITIALIZED: return "NOT_INITIALIZED";
    case PL_DEVICE_BUSY: return "DEVICE_BUSY";
    case PL_HARDWARE_FAULT: return "HARDWARE_FAULT";
    case PL_TIMEOUT: return "TIMEOUT";
    case PL_NOT_SUPPORTED: return "NOT_SUPPORTED";
    case PL_BUFFER_TOO_SMALL: return "BUFFER_TOO_SMALL";
    default: return "?";
    }
}

static void print_line_state(const pl_line_state_t *s)
{
    printf("  Конвейер: %s, %u RPM, импульсы=%u, E-STOP=%s\n",
           s->conveyor.running ? "РАБОТА" : "СТОП",
           s->conveyor.speed_rpm,
           s->conveyor.pulse_count,
           s->conveyor.emergency_stop ? "ДА" : "нет");
    printf("  Датчик IN:  %s (ADC=%u, cnt=%u)\n",
           s->sensor_in.triggered ? "СРАБОТАЛ" : "---",
           s->sensor_in.raw_adc, s->sensor_in.trigger_count);
    printf("  Датчик OUT: %s (ADC=%u, cnt=%u)\n",
           s->sensor_out.triggered ? "СРАБОТАЛ" : "---",
           s->sensor_out.raw_adc, s->sensor_out.trigger_count);
    printf("  Привод:     %s, циклов=%u, авария=%s\n",
           s->actuator.extended ? "ВЫДВИНУТ" : "ВТЯНУТ",
           s->actuator.cycle_count,
           s->actuator.fault ? "ДА" : "нет");
    printf("  Деталей обработано: %u, событий аварий: %u\n",
           s->parts_processed, s->fault_events);
}

static pl_status_t ioctl_call(uint32_t code, const void *in, uint32_t in_sz,
                              void *out, uint32_t out_sz, uint32_t *ret)
{
    return io_dispatch_device_control(code, in, in_sz, out, out_sz, ret);
}

/** Симуляция прохождения детали по линии (тест без реального железа). */
static void simulate_part_cycle(void)
{
    pl_ioctl_inject_sensor_t inj;
    uint32_t br = 0;

    printf("\n--- Симуляция цикла детали ---\n");

    inj.sensor_id = PL_DEV_SENSOR_IN;
    inj.triggered = true;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);
    for (int i = 0; i < 30; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }
    inj.triggered = false;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);

    for (int i = 0; i < 40; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }

    inj.sensor_id = PL_DEV_SENSOR_OUT;
    inj.triggered = true;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);
    for (int i = 0; i < 20; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }
    inj.triggered = false;
    ioctl_call(PL_IOCTL_INJECT_SENSOR, &inj, sizeof(inj), NULL, 0, &br);

    for (int i = 0; i < 10; i++) {
        hal_timer_poll();
        pl_sleep_ms(50);
    }
}

static uint16_t modbus_crc(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++)
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    return crc;
}

static void demo_modbus_read(void)
{
    uint8_t req[8];
    req[0] = 0x01;
    req[1] = 0x03;
    req[2] = 0x00;
    req[3] = 0x00;
    req[4] = 0x00;
    req[5] = 0x05;
    uint16_t crc = modbus_crc(req, 6);
    req[6] = (uint8_t)(crc & 0xFF);
    req[7] = (uint8_t)(crc >> 8);

    uint8_t resp[64];
    uint16_t len = modbus_slave_process_request(req, sizeof(req), resp, sizeof(resp));
    printf("\n--- Modbus RTU (чтение 5 регистров) ---\n");
    printf("  Ответ (%u байт):", len);
    for (uint16_t i = 0; i < len; i++)
        printf(" %02X", resp[i]);
    printf("\n");
}

int main(void)
{
    pl_console_init();

    printf("====================================================\n");
    printf("  VPLD - Virtual Production Line Drivers\n");
    printf("  Дипломный проект: драйверы оборудования линии\n");
    printf("====================================================\n\n");

    pl_status_t st = pl_system_init();
    if (st != PL_OK) {
        printf("Ошибка инициализации: %s\n", status_str(st));
        return 1;
    }
    printf("Подсистема инициализирована.\n");

    pl_ioctl_set_speed_t speed = { .speed_rpm = 900 };
    uint32_t br = 0;
    st = ioctl_call(PL_IOCTL_SET_SPEED, &speed, sizeof(speed), NULL, 0, &br);
    printf("Установка скорости 900 RPM: %s\n", status_str(st));

    st = ioctl_call(PL_IOCTL_START_CONVEYOR, NULL, 0, NULL, 0, &br);
    printf("Старт конвейера: %s\n", status_str(st));

    pl_line_state_t line;
    st = ioctl_call(PL_IOCTL_GET_LINE_STATE, NULL, 0, &line, sizeof(line), &br);
    if (st == PL_OK)
        print_line_state(&line);

    simulate_part_cycle();

    st = ioctl_call(PL_IOCTL_GET_LINE_STATE, NULL, 0, &line, sizeof(line), &br);
    if (st == PL_OK) {
        printf("\n--- Состояние после цикла ---\n");
        print_line_state(&line);
    }

    demo_modbus_read();

    ioctl_call(PL_IOCTL_STOP_CONVEYOR, NULL, 0, NULL, 0, &br);
    printf("\nКонвейер остановлен.\n");

    pl_system_shutdown();
    printf("Завершение работы.\n");
    return 0;
}
