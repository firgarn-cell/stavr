/**
 * @file hal_gpio.h
 * @brief Аппаратно-независимый слой GPIO (эмуляция портов микроконтроллера/ПЛК).
 */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>
#include <stdbool.h>
#include "pl_types.h"

#define HAL_GPIO_PORT_COUNT 2
#define HAL_GPIO_PIN_COUNT  16

pl_status_t hal_gpio_init(void);
void        hal_gpio_shutdown(void);

pl_status_t hal_gpio_set_pin(uint8_t port, uint8_t pin, bool level);
pl_status_t hal_gpio_get_pin(uint8_t port, uint8_t pin, bool *level);
pl_status_t hal_gpio_toggle_pin(uint8_t port, uint8_t pin);

#endif /* HAL_GPIO_H */
