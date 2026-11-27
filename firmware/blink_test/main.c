#include <stdint.h>

#define RCC_BASE 0x40021000U
#define GPIOA_BASE 0x48000000U
#define USART2_BASE 0x40004400U

#define RCC_AHB2ENR (*(volatile uint32_t *)(RCC_BASE + 0x4CU))
#define RCC_APB1ENR1 (*(volatile uint32_t *)(RCC_BASE + 0x58U))
#define GPIOA_MODER (*(volatile uint32_t *)(GPIOA_BASE + 0x00U))
#define GPIOA_AFRL (*(volatile uint32_t *)(GPIOA_BASE + 0x20U))
#define GPIOA_ODR (*(volatile uint32_t *)(GPIOA_BASE + 0x14U))

#define USART2_CR1 (*(volatile uint32_t *)(USART2_BASE + 0x00U))
#define USART2_CR2 (*(volatile uint32_t *)(USART2_BASE + 0x04U))
#define USART2_BRR (*(volatile uint32_t *)(USART2_BASE + 0x0CU))
#define USART2_ISR (*(volatile uint32_t *)(USART2_BASE + 0x1CU))
#define USART2_TDR (*(volatile uint32_t *)(USART2_BASE + 0x28U))

#define GPIOAEN (1U << 0U)
#define USART2EN (1U << 17U)
#define LED_PIN 5U
#define TX_PIN 2U

#define USART_CR1_UE (1U << 0U)
#define USART_CR1_TE (1U << 3U)
#define USART_ISR_TXE (1U << 7U)

static void delay(void)
{
    volatile uint32_t i;
    for (i = 0U; i < 500000U; ++i) {
        asm volatile("nop");
    }
}

static void usart2_write_char(char character)
{
    while ((USART2_ISR & USART_ISR_TXE) == 0U) {
        asm volatile("nop");
    }
    USART2_TDR = (uint32_t)character;
}

static void usart2_write(const char *text)
{
    while (*text != '\0') {
        usart2_write_char(*text++);
    }
}

static void usart2_write_u32(uint32_t value)
{
    char digits[10];
    uint32_t length = 0U;

    do {
        digits[length++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    while (length != 0U) {
        usart2_write_char(digits[--length]);
    }
}

int main(void)
{
    RCC_AHB2ENR |= GPIOAEN;

    const uint32_t pin_mode_mask = 3U << (LED_PIN * 2U);
    const uint32_t pin_output_mode = 1U << (LED_PIN * 2U);
    GPIOA_MODER = (GPIOA_MODER & ~pin_mode_mask) | pin_output_mode;

    GPIOA_MODER = (GPIOA_MODER & ~(3U << (TX_PIN * 2U))) |
                  (2U << (TX_PIN * 2U));
    GPIOA_AFRL = (GPIOA_AFRL & ~(15U << (TX_PIN * 4U))) |
                 (7U << (TX_PIN * 4U));

    RCC_APB1ENR1 |= USART2EN;
    USART2_CR1 = 0U;
    USART2_CR2 = 0U;
    USART2_BRR = 139U;
    USART2_CR1 = USART_CR1_TE | USART_CR1_UE;

    usart2_write("NUCLEO-G474RE blink test ready\r\n");
    usart2_write("Serial: USART2 PA2 TX, 115200 baud, 8N1\r\n");

    uint32_t toggle_count = 0U;
    while (1) {
        GPIOA_ODR ^= 1U << LED_PIN;
        ++toggle_count;
        usart2_write("LED toggle #");
        usart2_write_u32(toggle_count);
        usart2_write("\r\n");
        delay();
    }
}
