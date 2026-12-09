#include <stdint.h>

#define REG32(address) (*(volatile uint32_t *)(uintptr_t)(address))

#define RCC_BASE 0x40021000U
#define RCC_CR REG32(RCC_BASE)
#define RCC_CFGR REG32(RCC_BASE + 0x04U)
#define RCC_AHB2ENR REG32(RCC_BASE + 0x4CU)
#define RCC_APB2RSTR REG32(RCC_BASE + 0x40U)
#define RCC_APB2ENR REG32(RCC_BASE + 0x60U)

#define GPIOA_BASE 0x48000000U
#define GPIOB_BASE 0x48000400U
#define GPIO_MODER(base) REG32((base) + 0x00U)
#define GPIO_OTYPER(base) REG32((base) + 0x04U)
#define GPIO_OSPEEDR(base) REG32((base) + 0x08U)
#define GPIO_PUPDR(base) REG32((base) + 0x0CU)
#define GPIO_BSRR(base) REG32((base) + 0x18U)
#define GPIO_AFRL(base) REG32((base) + 0x20U)
#define GPIO_AFRH(base) REG32((base) + 0x24U)

#define TIM1_BASE 0x40012C00U
#define TIM1_CR1 REG32(TIM1_BASE)
#define TIM1_CR2 REG32(TIM1_BASE + 0x04U)
#define TIM1_SMCR REG32(TIM1_BASE + 0x08U)
#define TIM1_DIER REG32(TIM1_BASE + 0x0CU)
#define TIM1_SR REG32(TIM1_BASE + 0x10U)
#define TIM1_EGR REG32(TIM1_BASE + 0x14U)
#define TIM1_CCMR1 REG32(TIM1_BASE + 0x18U)
#define TIM1_CCMR2 REG32(TIM1_BASE + 0x1CU)
#define TIM1_CCER REG32(TIM1_BASE + 0x20U)
#define TIM1_CNT REG32(TIM1_BASE + 0x24U)
#define TIM1_PSC REG32(TIM1_BASE + 0x28U)
#define TIM1_ARR REG32(TIM1_BASE + 0x2CU)
#define TIM1_RCR REG32(TIM1_BASE + 0x30U)
#define TIM1_CCR1 REG32(TIM1_BASE + 0x34U)
#define TIM1_CCR2 REG32(TIM1_BASE + 0x38U)
#define TIM1_CCR3 REG32(TIM1_BASE + 0x3CU)
#define TIM1_BDTR REG32(TIM1_BASE + 0x44U)

#define RCC_GPIOAEN (1U << 0U)
#define RCC_GPIOBEN (1U << 1U)
#define RCC_TIM1EN (1U << 11U)
#define RCC_HSION (1U << 8U)
#define RCC_HSIRDY (1U << 10U)
#define TIM1_CEN (1U << 0U)
#define TIM1_ARPE (1U << 7U)
#define TIM1_OSSI (1U << 10U)
#define TIM1_OSSR (1U << 11U)
#define TIM1_BKE (1U << 12U)
#define TIM1_BIF (1U << 7U)
#define TIM1_BDTR_BKIN_IDLE_CONFIG 0x1C00U

#define GPIOA_HIN_MASK ((1U << 8U) | (1U << 9U) | (1U << 10U))
#define GPIOA_LIN_MASK (1U << 7U)
#define GPIOB_LIN_MASK ((1U << 0U) | (1U << 1U))
#define GPIOA_GATE_MASK (GPIOA_HIN_MASK | GPIOA_LIN_MASK)
#define GPIOB_GATE_MASK GPIOB_LIN_MASK
#define GPIOA_BKIN_PIN (1U << 6U)

volatile uint32_t tim1_bkin_idle_status;

static void set_gpio_mode(uintptr_t base, uint32_t pin_mask, uint32_t mode)
{
    uint32_t register_value = GPIO_MODER(base);
    uint32_t field_mask = 0U;
    uint32_t field_value = 0U;

    for (uint32_t pin = 0U; pin < 16U; ++pin) {
        if ((pin_mask & (1U << pin)) != 0U) {
            uint32_t shift = pin * 2U;
            field_mask |= 3U << shift;
            field_value |= mode << shift;
        }
    }

    GPIO_MODER(base) = (register_value & ~field_mask) | field_value;
}

static void prepare_safe_gpio_levels(void)
{
    RCC_AHB2ENR |= RCC_GPIOAEN | RCC_GPIOBEN;
    (void)RCC_AHB2ENR;

    GPIO_BSRR(GPIOA_BASE) = (GPIOA_HIN_MASK << 16U) | GPIOA_LIN_MASK;
    GPIO_BSRR(GPIOB_BASE) = GPIOB_LIN_MASK;

    GPIO_OTYPER(GPIOA_BASE) &= ~GPIOA_GATE_MASK;
    GPIO_OTYPER(GPIOB_BASE) &= ~GPIOB_GATE_MASK;

    for (uint32_t pin = 0U; pin < 16U; ++pin) {
        if ((GPIOA_GATE_MASK & (1U << pin)) != 0U) {
            uint32_t shift = pin * 2U;
            GPIO_PUPDR(GPIOA_BASE) &= ~(3U << shift);
            GPIO_OSPEEDR(GPIOA_BASE) &= ~(3U << shift);
        }
        if ((GPIOB_GATE_MASK & (1U << pin)) != 0U) {
            uint32_t shift = pin * 2U;
            GPIO_PUPDR(GPIOB_BASE) &= ~(3U << shift);
            GPIO_OSPEEDR(GPIOB_BASE) &= ~(3U << shift);
        }
    }

    set_gpio_mode(GPIOA_BASE, GPIOA_GATE_MASK, 1U);
    set_gpio_mode(GPIOB_BASE, GPIOB_GATE_MASK, 1U);
}

static int select_hsi16_clock(void)
{
    RCC_CR |= RCC_HSION;
    uint32_t timeout = 1000000U;
    while ((RCC_CR & RCC_HSIRDY) == 0U && timeout > 0U) {
        --timeout;
    }
    if (timeout == 0U) {
        return 0;
    }

    uint32_t cfgr = RCC_CFGR;
    cfgr &= ~((3U << 0U) | (15U << 4U) | (7U << 8U) | (7U << 11U));
    RCC_CFGR = cfgr;

    timeout = 1000000U;
    while ((RCC_CFGR & (3U << 2U)) != 0U && timeout > 0U) {
        --timeout;
    }
    return timeout != 0U;
}

static void configure_tim1_idle_outputs(void)
{
    RCC_APB2RSTR |= RCC_TIM1EN;
    (void)RCC_APB2RSTR;
    RCC_APB2RSTR &= ~RCC_TIM1EN;
    RCC_APB2ENR |= RCC_TIM1EN;
    (void)RCC_APB2ENR;

    TIM1_CR1 = 0U;
    TIM1_CR2 = (1U << 9U) | (1U << 11U) | (1U << 13U);
    TIM1_SMCR = 0U;
    TIM1_DIER = 0U;
    TIM1_CCMR1 = 0x6868U;
    TIM1_CCMR2 = 0x0068U;
    TIM1_CCER = 0U;
    TIM1_CNT = 0U;
    TIM1_PSC = 0U;
    TIM1_ARR = 799U;
    TIM1_RCR = 0U;
    TIM1_CCR1 = 400U;
    TIM1_CCR2 = 400U;
    TIM1_CCR3 = 400U;
    TIM1_EGR = 1U;
    TIM1_SR = 0U;

    TIM1_BDTR = TIM1_OSSI | TIM1_OSSR;
    TIM1_CCER = 0x0DDDU;
    TIM1_CR1 = TIM1_ARPE;
}

static void select_tim1_alternate_functions(void)
{
    GPIO_PUPDR(GPIOA_BASE) &= ~(3U << (6U * 2U));
    GPIO_OSPEEDR(GPIOA_BASE) &= ~(3U << (6U * 2U));
    GPIO_AFRL(GPIOA_BASE) =
        (GPIO_AFRL(GPIOA_BASE) & ~(15U << (6U * 4U))) | (6U << (6U * 4U));
    set_gpio_mode(GPIOA_BASE, GPIOA_BKIN_PIN, 2U);

    GPIO_AFRL(GPIOA_BASE) =
        (GPIO_AFRL(GPIOA_BASE) & ~(15U << 28U)) | (6U << 28U);
    GPIO_AFRH(GPIOA_BASE) =
        (GPIO_AFRH(GPIOA_BASE) & ~0xFFFU) | 0x666U;
    GPIO_AFRL(GPIOB_BASE) =
        (GPIO_AFRL(GPIOB_BASE) & ~0xFFU) | 0x66U;

    set_gpio_mode(GPIOA_BASE, GPIOA_GATE_MASK, 2U);
    set_gpio_mode(GPIOB_BASE, GPIOB_GATE_MASK, 2U);
}

int main(void)
{
    prepare_safe_gpio_levels();
    if (!select_hsi16_clock()) {
        tim1_bkin_idle_status = 0xBAD00001U;
        for (;;) {
            __asm volatile("nop");
        }
    }

    configure_tim1_idle_outputs();
    select_tim1_alternate_functions();
    TIM1_SR = ~TIM1_BIF;
    TIM1_BDTR = TIM1_BDTR_BKIN_IDLE_CONFIG;
    TIM1_CR1 = TIM1_ARPE | TIM1_CEN;

    for (;;) {
        tim1_bkin_idle_status = TIM1_SR;
        __asm volatile("nop");
    }
}
