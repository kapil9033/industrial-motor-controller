#include "application/six_step_drive.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"

#include <cstdint>

#ifndef M55_ENABLE_MOTOR_OUTPUT
#define M55_ENABLE_MOTOR_OUTPUT 0
#endif

namespace {

volatile std::uint32_t& register32(std::uintptr_t address) noexcept
{
    return *reinterpret_cast<volatile std::uint32_t*>(address);
}

std::uint32_t read_register(std::uintptr_t address) noexcept
{
    return *reinterpret_cast<volatile const std::uint32_t*>(address);
}

constexpr std::uintptr_t kRcc = 0x40021000U;
constexpr std::uintptr_t kTim1 = 0x40012C00U;
constexpr std::uint32_t kTim1Clock = 1U << 11U;

void force_tim1_disabled() noexcept
{
    register32(kRcc + 0x40U) |= kTim1Clock;
    (void)read_register(kRcc + 0x40U);
    register32(kRcc + 0x40U) &= ~kTim1Clock;
    register32(kRcc + 0x60U) |= kTim1Clock;
    (void)read_register(kRcc + 0x60U);

    register32(kTim1 + 0x44U) = 0U;
    register32(kTim1 + 0x20U) = 0U;
    register32(kTim1) = 0U;
    register32(kTim1 + 0x60U) = 0U;
    register32(kTim1 + 0x64U) = 0U;
}

} // namespace

extern "C" {

struct MotorRunTestObservation {
    std::uint32_t samples;
    std::uint32_t cr1;
    std::uint32_t ccer;
    std::uint32_t bdtr;
    std::uint32_t af1;
    std::uint32_t af2;
    std::uint32_t timer_register_mismatch_latched;
    std::uint32_t motor_output_enabled;
    std::uint32_t commutation_configured;
};

volatile MotorRunTestObservation motor_run_test_observation{};

}

int main()
{
    static_assert(M55_ENABLE_MOTOR_OUTPUT == 0,
                  "motor run test output must remain disabled");

    force_tim1_disabled();

    app::SixStepDrive drive{mc::profiles::DB42S03HallProfile::observed_sequence};
    drive.disable();

    for (;;) {
        force_tim1_disabled();

        auto& observation = motor_run_test_observation;
        observation.cr1 = read_register(kTim1);
        observation.ccer = read_register(kTim1 + 0x20U);
        observation.bdtr = read_register(kTim1 + 0x44U);
        observation.af1 = read_register(kTim1 + 0x60U);
        observation.af2 = read_register(kTim1 + 0x64U);

        if (observation.cr1 != 0U || observation.ccer != 0U ||
            observation.bdtr != 0U || observation.af1 != 0U ||
            observation.af2 != 0U) {
            observation.timer_register_mismatch_latched = 1U;
        }

        observation.motor_output_enabled = 0U;
        observation.commutation_configured = 0U;
        ++observation.samples;

        drive.disable();
        __asm volatile("nop");
    }
}
