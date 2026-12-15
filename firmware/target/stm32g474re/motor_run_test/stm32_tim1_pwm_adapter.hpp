#pragma once

#include "platform_interfaces.hpp"

#include <cstdint>

#ifndef M55_TIM1_DEADTIME_DTG
#define M55_TIM1_DEADTIME_DTG 32U
#endif

namespace target {

inline constexpr std::uint32_t kTim1ClockHz = 16'000'000U;
inline constexpr std::uint32_t kTim1PwmFrequencyHz = 20'000U;
inline constexpr std::uint32_t kTim1Prescaler = 0U;
inline constexpr std::uint32_t kTim1AutoReload = 799U;
inline constexpr std::uint32_t kTim1DeadtimeDtg = M55_TIM1_DEADTIME_DTG;
// TIM1_AF1.BKINE (RM0440): external BKIN enabled; no source inversion.
// This restores the documented reset setting, not a physical qualification.
inline constexpr std::uint32_t kTim1Af1Expected = 1U << 0U;

static_assert(kTim1DeadtimeDtg <= 127U,
              "M55 uses only the linear TIM1 DTG encoding range");
static_assert(kTim1ClockHz /
                      ((kTim1Prescaler + 1U) * (kTim1AutoReload + 1U)) ==
                  kTim1PwmFrequencyHz,
              "TIM1 clock, prescaler and period must agree");

constexpr std::uint32_t tim1_deadtime_ns() noexcept
{
    const std::uint64_t numerator =
        static_cast<std::uint64_t>(kTim1DeadtimeDtg) * 1'000'000'000ULL;
    return static_cast<std::uint32_t>(
        (numerator + kTim1ClockHz - 1U) / kTim1ClockHz);
}

// Bitmask: initialization checks that failed; zero means no failure observed.
enum Tim1InitFailure : std::uint32_t {
    InitClockSelection = 1U << 0U,
    InitClockReadback = 1U << 1U,
    InitTimerReadback = 1U << 2U,
    InitBreakGpioRoute = 1U << 3U,
    InitBreakLatched = 1U << 4U,
    InitPhaseGpioRoute = 1U << 5U
};

// Read-only startup checkpoints; do not infer physical trip timing.
struct BreakStartupTrace {
    std::uint32_t valid{0}, af1_reset{0}, af1_configured{0};
    std::uint32_t sr_before_enable{0}, sr_after_enable{0}, sr_after_counter{0};
    std::uint32_t pa6_before_enable{0}, pa6_after_enable{0};
};

class Stm32Tim1PwmAdapter final : public platform::IPwm {
public:
    bool initialize() noexcept;
    std::uint32_t initialization_failures() const noexcept { return init_failures_; }
    BreakStartupTrace break_trace() const noexcept { return break_trace_; }
    bool phase_gpio_analog_mode() const noexcept;
    // Last apply() rejection: 0 none, 1 not initialized, 2 frequency, 3 duty cap/range,
    // 4 BIF set before, 5 invalid phase pattern, 6 pulse range, 7 BIF set after UG,
    // 8 MOE did not stay set, 9 BIF set after MOE. BDTR/SR are captured at the failure.
    std::uint32_t apply_failure() const noexcept { return apply_fail_; }
    std::uint32_t apply_failure_bdtr() const noexcept { return apply_bdtr_; }
    std::uint32_t apply_failure_sr() const noexcept { return apply_sr_; }
    bool force_disabled() noexcept override;
    bool apply(const mc::GatePattern& pattern,
               mc::PwmSettings settings) noexcept override;

private:
    BreakStartupTrace break_trace_{};
    bool initialized_{false};
    std::uint32_t init_failures_{0U};
    void note_apply_failure(std::uint32_t code) noexcept;
    std::uint32_t apply_fail_{0U};
    std::uint32_t apply_bdtr_{0U};
    std::uint32_t apply_sr_{0U};
};

class Tim1BreakFaultInput final : public platform::IFaultInput {
public:
    bool hardware_trip_active() const noexcept override;
};

} // namespace target
