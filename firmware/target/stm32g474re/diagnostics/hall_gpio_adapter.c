#include "hall_gpio_adapter.h"

#define RCC_BASE 0x40021000U
#define GPIOA_BASE 0x48000000U
#define GPIOB_BASE 0x48000400U

#define RCC_AHB2ENR (*(volatile uint32_t *)(RCC_BASE + 0x4CU))
#define GPIOA_MODER (*(volatile uint32_t *)(GPIOA_BASE + 0x00U))
#define GPIOA_PUPDR (*(volatile uint32_t *)(GPIOA_BASE + 0x0CU))
#define GPIOA_IDR (*(volatile const uint32_t *)(GPIOA_BASE + 0x10U))
#define GPIOB_MODER (*(volatile uint32_t *)(GPIOB_BASE + 0x00U))
#define GPIOB_PUPDR (*(volatile uint32_t *)(GPIOB_BASE + 0x0CU))
#define GPIOB_IDR (*(volatile const uint32_t *)(GPIOB_BASE + 0x10U))

#define GPIOAEN (1U << 0U)
#define GPIOBEN (1U << 1U)
#define H1_PIN 15U
#define H2_PIN 3U
#define H3_PIN 10U

void stm32g474re_hall_gpio_init_after_electrical_verification(void)
{
    const uint32_t gpioa_mask = 3U << (H1_PIN * 2U);
    const uint32_t gpiob_mask =
        (3U << (H2_PIN * 2U)) | (3U << (H3_PIN * 2U));

    RCC_AHB2ENR |= GPIOAEN | GPIOBEN;
    (void)RCC_AHB2ENR;

    GPIOA_PUPDR &= ~gpioa_mask;
    GPIOB_PUPDR &= ~gpiob_mask;
    GPIOA_MODER &= ~gpioa_mask;
    GPIOB_MODER &= ~gpiob_mask;
}

uint8_t stm32g474re_hall_gpio_read_raw(void)
{
    uint8_t hall_state = 0U;

    if ((GPIOA_IDR & (1U << H1_PIN)) != 0U) {
        hall_state |= 1U;
    }
    if ((GPIOB_IDR & (1U << H2_PIN)) != 0U) {
        hall_state |= 2U;
    }
    if ((GPIOB_IDR & (1U << H3_PIN)) != 0U) {
        hall_state |= 4U;
    }
    return hall_state;
}
