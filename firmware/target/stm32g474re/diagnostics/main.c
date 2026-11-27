#include <stdint.h>

#define RCC_BASE 0x40021000U
#define GPIOA_BASE 0x48000000U
#define USART2_BASE 0x40004400U

#define RCC_AHB2ENR (*(volatile uint32_t *)(RCC_BASE + 0x4CU))
#define RCC_APB1ENR1 (*(volatile uint32_t *)(RCC_BASE + 0x58U))
#define GPIOA_MODER (*(volatile uint32_t *)(GPIOA_BASE + 0x00U))
#define GPIOA_OTYPER (*(volatile uint32_t *)(GPIOA_BASE + 0x04U))
#define GPIOA_PUPDR (*(volatile uint32_t *)(GPIOA_BASE + 0x0CU))
#define GPIOA_BSRR (*(volatile uint32_t *)(GPIOA_BASE + 0x18U))
#define GPIOA_AFRL (*(volatile uint32_t *)(GPIOA_BASE + 0x20U))

#define USART2_CR1 (*(volatile uint32_t *)(USART2_BASE + 0x00U))
#define USART2_CR2 (*(volatile uint32_t *)(USART2_BASE + 0x04U))
#define USART2_CR3 (*(volatile uint32_t *)(USART2_BASE + 0x08U))
#define USART2_BRR (*(volatile uint32_t *)(USART2_BASE + 0x0CU))
#define USART2_ISR (*(volatile uint32_t *)(USART2_BASE + 0x1CU))
#define USART2_TDR (*(volatile uint32_t *)(USART2_BASE + 0x28U))

#define GPIOAEN (1U << 0U)
#define USART2EN (1U << 17U)
#define LED_PIN 5U
#define UART_TX_PIN 2U

#define USART_CR1_UE (1U << 0U)
#define USART_CR1_TE (1U << 3U)
#define USART_ISR_TXE_TXFNF (1U << 7U)

static void delay(void)
{
    for (volatile uint32_t i = 0U; i < 1800000U; ++i) {
        __asm volatile("nop");
    }
}

static void uart_write_char(char character)
{
    while ((USART2_ISR & USART_ISR_TXE_TXFNF) == 0U) {
        __asm volatile("nop");
    }
    USART2_TDR = (uint32_t)(uint8_t)character;
}

static void uart_write(const char *text)
{
    while (*text != '\0') {
        uart_write_char(*text);
        ++text;
    }
}

static void uart_write_u32(uint32_t value)
{
    char digits[10];
    uint32_t length = 0U;

    do {
        digits[length] = (char)('0' + (value % 10U));
        ++length;
        value /= 10U;
    } while (value != 0U);

    while (length != 0U) {
        --length;
        uart_write_char(digits[length]);
    }
}

static void gpio_init(void)
{
    RCC_AHB2ENR |= GPIOAEN;
    (void)RCC_AHB2ENR;

    GPIOA_BSRR = 1U << (LED_PIN + 16U);

    const uint32_t led_mode_mask = 3U << (LED_PIN * 2U);
    GPIOA_MODER = (GPIOA_MODER & ~led_mode_mask) | (1U << (LED_PIN * 2U));
    GPIOA_OTYPER &= ~(1U << LED_PIN);
    GPIOA_PUPDR &= ~led_mode_mask;

    const uint32_t tx_mode_mask = 3U << (UART_TX_PIN * 2U);
    GPIOA_MODER = (GPIOA_MODER & ~tx_mode_mask) | (2U << (UART_TX_PIN * 2U));
    GPIOA_OTYPER &= ~(1U << UART_TX_PIN);
    GPIOA_PUPDR &= ~tx_mode_mask;

    const uint32_t tx_af_mask = 15U << (UART_TX_PIN * 4U);
    GPIOA_AFRL = (GPIOA_AFRL & ~tx_af_mask) | (7U << (UART_TX_PIN * 4U));
}

static void uart_init(void)
{
    RCC_APB1ENR1 |= USART2EN;
    (void)RCC_APB1ENR1;

    USART2_CR1 = 0U;
    USART2_CR2 = 0U;
    USART2_CR3 = 0U;
    USART2_BRR = 139U;
    USART2_CR1 = USART_CR1_TE | USART_CR1_UE;
}

int main(void)
{
    gpio_init();
    uart_init();

    uart_write("\r\nFirmware V0.2 diagnostics\r\n");
    uart_write("LED heartbeat: PA5; USART2 TX: PA2, 115200 8N1\r\n");
    uart_write("No Hall, gate-driver, or motor PWM pins are configured.\r\n");
    uart_write("Hardware gate-off state is NOT verified; do not energize.\r\n");

    uint32_t heartbeat_count = 0U;
    for (;;) {
        GPIOA_BSRR = 1U << LED_PIN;
        uart_write("Heartbeat #");
        uart_write_u32(heartbeat_count);
        uart_write("\r\n");
        delay();

        GPIOA_BSRR = 1U << (LED_PIN + 16U);
        ++heartbeat_count;
        delay();
    }
}
