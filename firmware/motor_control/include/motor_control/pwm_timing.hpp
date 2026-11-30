#pragma once
#include <cstdint>
#include <optional>

namespace mc {
// Abstract edge-aligned counter arithmetic. No device addresses or register writes.
// Values are simulation inputs, not recommended switching parameters.
struct PwmTiming {
    std::uint32_t clock_hz{}, frequency_hz{}, divider{}, period_counts{};
};
std::optional<PwmTiming> plan_pwm(std::uint32_t clock_hz,
                                  std::uint32_t frequency_hz) noexcept;
std::optional<std::uint32_t> compare_counts(const PwmTiming& timing,
                                            unsigned permille) noexcept;
// Abstract blanking interval, rounded upward in base clock ticks.
// Not an STM32 DTG encoding or evidence of electrical dead time.
std::optional<std::uint32_t> blanking_ticks(std::uint32_t clock_hz,
                                            std::uint32_t nanoseconds) noexcept;
}
