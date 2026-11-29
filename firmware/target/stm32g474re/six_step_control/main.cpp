#include "application/six_step_drive.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"

#include <array>
#include <cstdint>

#define REGISTER32(address) (*(volatile std::uint32_t *)(address))

#define RCC_APB2RSTR REGISTER32(0x40021040U)
#define RCC_APB2ENR REGISTER32(0x40021060U)
#define RCC_TIM1_BIT (1UL << 11U)

#define TIM1_CR1 REGISTER32(0x40012C00U)
#define TIM1_CCER REGISTER32(0x40012C20U)
#define TIM1_BDTR REGISTER32(0x40012C44U)
#define TIM1_AF1 REGISTER32(0x40012C60U)
#define TIM1_AF2 REGISTER32(0x40012C64U)

namespace {

struct Tim1PhaseRoute {
    std::uint8_t high_pin;
    std::uint8_t low_pin;
    std::uint8_t channel;
};

// Build-time routing review only. GPIO alternate functions are never selected.
constexpr std::array<Tim1PhaseRoute, 3U> kReviewedRoutes{{
    {8U, 7U, 1U},   // PA8 / PA7, TIM1_CH1 / CH1N
    {9U, 0U, 2U},   // PA9 / PB0, TIM1_CH2 / CH2N
    {10U, 1U, 3U}   // PA10 / PB1, TIM1_CH3 / CH3N
}};

static_assert(kReviewedRoutes[0U].channel == 1U, "TIM1 channel review changed");
static_assert(kReviewedRoutes[1U].channel == 2U, "TIM1 channel review changed");
static_assert(kReviewedRoutes[2U].channel == 3U, "TIM1 channel review changed");

void tim1_force_disabled()
{
    RCC_APB2RSTR |= RCC_TIM1_BIT;
    (void)RCC_APB2RSTR;
    RCC_APB2RSTR &= ~RCC_TIM1_BIT;
    RCC_APB2ENR |= RCC_TIM1_BIT;
    (void)RCC_APB2ENR;

    // Counter, channel enables, MOE, AOE, BREAK inputs and internal break sources off.
    TIM1_BDTR = 0U;
    TIM1_CCER = 0U;
    TIM1_CR1 = 0U;
    TIM1_AF1 = 0U;
    TIM1_AF2 = 0U;
}

} // namespace

int main()
{
    tim1_force_disabled();

    app::SixStepDrive drive{mc::profiles::DB42S03HallProfile::observed_sequence};
    drive.disable();

    // No Hall GPIO, GPIO alternate function, PWM register, comparator or break setup.
    // The DB42S03 table is intentionally absent until bench phase alignment is recorded.
    for (;;) {
        __asm volatile("nop");
    }
}
