#include <stdint.h>

#define REGISTER32(address) (*(volatile uint32_t *)(address))

#define RCC_APB2RSTR REGISTER32(0x40021040U)
#define RCC_APB2ENR REGISTER32(0x40021060U)
#define RCC_TIM1_BIT (1UL << 11U)

#define TIM1_CR1 REGISTER32(0x40012C00U)
#define TIM1_CCER REGISTER32(0x40012C20U)
#define TIM1_BDTR REGISTER32(0x40012C44U)
#define TIM1_AF1 REGISTER32(0x40012C60U)
#define TIM1_AF2 REGISTER32(0x40012C64U)

int main(void)
{
    // Start with TIM1 reset. Leave its bus clock on for debugger readback.
    RCC_APB2RSTR |= RCC_TIM1_BIT;
    (void)RCC_APB2RSTR;
    RCC_APB2RSTR &= ~RCC_TIM1_BIT;
    RCC_APB2ENR |= RCC_TIM1_BIT;
    (void)RCC_APB2ENR;

    // MOE, AOE, BREAK enables, counter and all capture/compare outputs off.
    TIM1_BDTR = 0U;
    TIM1_CCER = 0U;
    TIM1_CR1 = 0U;
    TIM1_AF1 = 0U;
    TIM1_AF2 = 0U;

    // GPIO and comparators stay at reset. There is no enable or recovery path.
    for (;;) {
        __asm volatile ("nop");
    }
}
