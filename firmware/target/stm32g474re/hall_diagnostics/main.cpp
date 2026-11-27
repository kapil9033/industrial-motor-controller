#include "communication/hall_telemetry.hpp"
#include "motor_control/hall_decoder.hpp"

#include <cstdint>

extern "C" {
#include "hall_gpio_adapter.h"
}

#ifndef M8_ENABLE_HALL_GPIO
#define M8_ENABLE_HALL_GPIO 0
#endif

#define RCC_BASE 0x40021000U
#define GPIOA_BASE 0x48000000U
#define USART2_BASE 0x40004400U

#define RCC_AHB2ENR (*(volatile std::uint32_t *)(RCC_BASE + 0x4CU))
#define RCC_APB1ENR1 (*(volatile std::uint32_t *)(RCC_BASE + 0x58U))
#define GPIOA_MODER (*(volatile std::uint32_t *)(GPIOA_BASE + 0x00U))
#define GPIOA_OTYPER (*(volatile std::uint32_t *)(GPIOA_BASE + 0x04U))
#define GPIOA_PUPDR (*(volatile std::uint32_t *)(GPIOA_BASE + 0x0CU))
#define GPIOA_BSRR (*(volatile std::uint32_t *)(GPIOA_BASE + 0x18U))
#define GPIOA_AFRL (*(volatile std::uint32_t *)(GPIOA_BASE + 0x20U))

#define USART2_CR1 (*(volatile std::uint32_t *)(USART2_BASE + 0x00U))
#define USART2_CR2 (*(volatile std::uint32_t *)(USART2_BASE + 0x04U))
#define USART2_CR3 (*(volatile std::uint32_t *)(USART2_BASE + 0x08U))
#define USART2_BRR (*(volatile std::uint32_t *)(USART2_BASE + 0x0CU))
#define USART2_ISR (*(volatile std::uint32_t *)(USART2_BASE + 0x1CU))
#define USART2_TDR (*(volatile std::uint32_t *)(USART2_BASE + 0x28U))

#define GPIOAEN (1U << 0U)
#define USART2EN (1U << 17U)
#define LED_PIN 5U
#define UART_TX_PIN 2U

#define USART_CR1_UE (1U << 0U)
#define USART_CR1_TE (1U << 3U)
#define USART_ISR_TXE_TXFNF (1U << 7U)

namespace {

constexpr mc::HallDecoder::Sequence kUnconfiguredHallSequence{};
mc::HallDecoder hall_decoder{kUnconfiguredHallSequence};
communication::HallTelemetryQueue hall_telemetry;

const volatile std::uint32_t hall_gpio_activation_gate =
    M8_ENABLE_HALL_GPIO != 0 ? 1U : 0U;

std::uint8_t previous_raw_state = 0xFFU;

void hall_sample_task();
void hall_telemetry_task();

void delay()
{
    for (volatile std::uint32_t i = 0U; i < 1800000U; ++i) {
        if ((i & 0x3FFU) == 0U && hall_gpio_activation_gate != 0U) {
            hall_sample_task();
            hall_telemetry_task();
        }
        __asm volatile("nop");
    }
}

void uart_write_char(char character)
{
    while ((USART2_ISR & USART_ISR_TXE_TXFNF) == 0U) {
        __asm volatile("nop");
    }
    USART2_TDR = static_cast<std::uint32_t>(
        static_cast<std::uint8_t>(character));
}

void uart_write(const char *text)
{
    while (*text != '\0') {
        uart_write_char(*text);
        ++text;
    }
}

void uart_write_u32(std::uint32_t value)
{
    char digits[10];
    std::uint32_t length = 0U;

    do {
        digits[length] = static_cast<char>('0' + (value % 10U));
        ++length;
        value /= 10U;
    } while (value != 0U);

    while (length != 0U) {
        --length;
        uart_write_char(digits[length]);
    }
}

void gpio_init()
{
    RCC_AHB2ENR |= GPIOAEN;
    (void)RCC_AHB2ENR;

    GPIOA_BSRR = 1U << (LED_PIN + 16U);

    const std::uint32_t led_mode_mask = 3U << (LED_PIN * 2U);
    GPIOA_MODER =
        (GPIOA_MODER & ~led_mode_mask) | (1U << (LED_PIN * 2U));
    GPIOA_OTYPER &= ~(1U << LED_PIN);
    GPIOA_PUPDR &= ~led_mode_mask;

    const std::uint32_t tx_mode_mask = 3U << (UART_TX_PIN * 2U);
    GPIOA_MODER =
        (GPIOA_MODER & ~tx_mode_mask) | (2U << (UART_TX_PIN * 2U));
    GPIOA_OTYPER &= ~(1U << UART_TX_PIN);
    GPIOA_PUPDR &= ~tx_mode_mask;

    const std::uint32_t tx_af_mask = 15U << (UART_TX_PIN * 4U);
    GPIOA_AFRL =
        (GPIOA_AFRL & ~tx_af_mask) | (7U << (UART_TX_PIN * 4U));
}

void uart_init()
{
    RCC_APB1ENR1 |= USART2EN;
    (void)RCC_APB1ENR1;

    USART2_CR1 = 0U;
    USART2_CR2 = 0U;
    USART2_CR3 = 0U;
    USART2_BRR = 139U;
    USART2_CR1 = USART_CR1_TE | USART_CR1_UE;
}

void write_raw_hall_sample(std::uint8_t raw_state, bool mapping_valid)
{
    uart_write("HALL H1=");
    uart_write_u32(raw_state & 1U);
    uart_write(" H2=");
    uart_write_u32((raw_state >> 1U) & 1U);
    uart_write(" H3=");
    uart_write_u32((raw_state >> 2U) & 1U);
    uart_write(" code=");
    uart_write_u32(raw_state);
    uart_write(mapping_valid ? " map=configured\r\n" : " map=UNCONFIGURED\r\n");
}

void hall_sample_task()
{
    const std::uint8_t raw_state = stm32g474re_hall_gpio_read_raw();
    if (raw_state == previous_raw_state) {
        return;
    }
    previous_raw_state = raw_state;

    const bool mapping_valid = hall_decoder.mapping_valid();
    write_raw_hall_sample(raw_state, mapping_valid);
    if (mapping_valid) {
        hall_decoder.update(raw_state);
        (void)hall_telemetry.try_publish(hall_decoder.snapshot());
    }
}

void hall_telemetry_task()
{
    if ((USART2_ISR & USART_ISR_TXE_TXFNF) == 0U) {
        return;
    }
    char next_byte = '\0';
    if (hall_telemetry.try_pop(next_byte)) {
        USART2_TDR = static_cast<std::uint32_t>(
            static_cast<std::uint8_t>(next_byte));
    }
}
} // namespace

int main()
{
    gpio_init();
    uart_init();

    uart_write("\r\nFirmware V0.2 Hall diagnostics\r\n");
    uart_write("LED heartbeat: PA5; USART2 TX: PA2, 115200 8N1\r\n");
    uart_write("No PWM or gate-driver controls are configured.\r\n");
    uart_write("Hall GPIO activation requires electrical approval.\r\n");

    if (hall_gpio_activation_gate != 0U) {
        stm32g474re_hall_gpio_init_after_electrical_verification();
        uart_write("Hall inputs active; rotate only under approved procedure.\r\n");
    } else {
        uart_write("Hall GPIO inactive; electrical verification is pending.\r\n");
    }

    std::uint32_t heartbeat_count = 0U;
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
