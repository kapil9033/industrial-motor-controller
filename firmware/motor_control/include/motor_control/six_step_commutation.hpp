#pragma once

#include "motor_control/hall_decoder.hpp"

#include <array>
#include <cstdint>

namespace mc {

enum class CommutationDirection : std::uint8_t {
    Forward,
    Reverse
};

struct PhaseInputs {
    // Physical input levels: HIN is active-high and LIN is active-low.
    bool hin{false};
    bool lin{true};
};

struct GatePattern {
    PhaseInputs u{};
    PhaseInputs v{};
    PhaseInputs w{};

    static constexpr GatePattern all_off() noexcept
    {
        return {};
    }
};

constexpr bool operator==(const PhaseInputs& left, const PhaseInputs& right) noexcept
{
    return left.hin == right.hin && left.lin == right.lin;
}

constexpr bool operator==(const GatePattern& left, const GatePattern& right) noexcept
{
    return left.u == right.u && left.v == right.v && left.w == right.w;
}

struct PwmSettings {
    std::uint32_t frequency_hz{0U};
    float duty_cycle{0.0F};
};

struct CommutationTable {
    std::array<GatePattern, 6U> forward{};
    std::array<GatePattern, 6U> reverse{};
};

class SixStepCommutator final {
public:
    explicit SixStepCommutator(HallDecoder::Sequence hall_sequence) noexcept;

    bool configure(const CommutationTable& table) noexcept;
    bool configured() const noexcept;
    bool set_pwm(PwmSettings settings) noexcept;
    PwmSettings pwm_settings() const noexcept;
    GatePattern output_for(std::uint8_t hall_state,
                           CommutationDirection direction) const noexcept;
    GatePattern all_off() const noexcept;

    static bool is_valid_pwm(PwmSettings settings) noexcept;
    static bool is_valid_table(const CommutationTable& table) noexcept;

private:
    std::size_t index_for(std::uint8_t hall_state) const noexcept;

    HallDecoder::Sequence hall_sequence_{};
    CommutationTable table_{};
    PwmSettings pwm_{};
    bool configured_{false};
};

} // namespace mc
