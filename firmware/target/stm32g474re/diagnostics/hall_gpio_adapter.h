#ifndef STM32G474RE_HALL_GPIO_ADAPTER_H
#define STM32G474RE_HALL_GPIO_ADAPTER_H

#include <stdint.h>

void stm32g474re_hall_gpio_init_after_electrical_verification(void);
uint8_t stm32g474re_hall_gpio_read_raw(void);

#endif
