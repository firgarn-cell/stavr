/**
 * @file hal_gpio.c
 * @brief Эмуляция GPIO-портов (двухпортовый контроллер линии).
 */
#include "hal_gpio.h"
#include <string.h>

static uint16_t g_ports[HAL_GPIO_PORT_COUNT];
static bool     g_initialized;

pl_status_t hal_gpio_init(void)
{
    memset(g_ports, 0, sizeof(g_ports));
    g_initialized = true;
    return PL_OK;
}

void hal_gpio_shutdown(void)
{
    g_initialized = false;
}

pl_status_t hal_gpio_set_pin(uint8_t port, uint8_t pin, bool level)
{
    if (!g_initialized || port >= HAL_GPIO_PORT_COUNT || pin >= HAL_GPIO_PIN_COUNT)
        return PL_INVALID_PARAM;

    uint16_t mask = (uint16_t)(1u << pin);
    if (level)
        g_ports[port] |= mask;
    else
        g_ports[port] &= (uint16_t)~mask;
    return PL_OK;
}

pl_status_t hal_gpio_get_pin(uint8_t port, uint8_t pin, bool *level)
{
    if (!level || !g_initialized || port >= HAL_GPIO_PORT_COUNT || pin >= HAL_GPIO_PIN_COUNT)
        return PL_INVALID_PARAM;

    *level = (g_ports[port] & (uint16_t)(1u << pin)) != 0;
    return PL_OK;
}

pl_status_t hal_gpio_toggle_pin(uint8_t port, uint8_t pin)
{
    bool level;
    pl_status_t st = hal_gpio_get_pin(port, pin, &level);
    if (st != PL_OK)
        return st;
    return hal_gpio_set_pin(port, pin, !level);
}
