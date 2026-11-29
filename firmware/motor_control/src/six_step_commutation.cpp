#include "motor_control/six_step_commutation.hpp"

namespace mc {

SixStepCommutator::SixStepCommutator(HallDecoder::Sequence hall_sequence) noexcept
    : hall_sequence_(hall_sequence)
{
}

bool SixStepCommutator::configure(const CommutationTable& table) noexcept
{
    if (!HallDecoder::is_valid_sequence(hall_sequence_) || !is_valid_table(table)) {
        configured_ = false;
        return false;
    }

    table_ = table;
    configured_ = true;
    return true;
}

bool SixStepCommutator::configured() const noexcept
{
    return configured_;
}

bool SixStepCommutator::set_pwm(PwmSettings settings) noexcept
{
    if (!is_valid_pwm(settings)) {
        pwm_ = {};
        return false;
    }

    pwm_ = settings;
    return true;
}

PwmSettings SixStepCommutator::pwm_settings() const noexcept
{
    return pwm_;
}

GatePattern SixStepCommutator::output_for(
    std::uint8_t hall_state, CommutationDirection direction) const noexcept
{
    if (!configured_) {
        return all_off();
    }

    const std::size_t index = index_for(hall_state);
    if (index == hall_sequence_.size()) {
        return all_off();
    }

    return direction == CommutationDirection::Forward
        ? table_.forward[index]
        : table_.reverse[index];
}

GatePattern SixStepCommutator::all_off() const noexcept
{
    return GatePattern::all_off();
}

bool SixStepCommutator::is_valid_pwm(PwmSettings settings) noexcept
{
    return settings.frequency_hz != 0U && settings.duty_cycle == settings.duty_cycle &&
           settings.duty_cycle >= 0.0F && settings.duty_cycle <= 1.0F;
}

bool SixStepCommutator::is_valid_table(const CommutationTable& table) noexcept
{
    const auto contains_invalid_phase = [](const GatePattern& pattern) noexcept {
        const auto is_all_off = [](const PhaseInputs& phase) noexcept {
            return phase == PhaseInputs{};
        };
        return is_all_off(pattern.u) && is_all_off(pattern.v) && is_all_off(pattern.w);
    };

    for (std::size_t index = 0U; index < table.forward.size(); ++index) {
        if (contains_invalid_phase(table.forward[index]) ||
            contains_invalid_phase(table.reverse[index])) {
            return false;
        }
    }
    return true;
}

std::size_t SixStepCommutator::index_for(std::uint8_t hall_state) const noexcept
{
    for (std::size_t index = 0U; index < hall_sequence_.size(); ++index) {
        if (hall_sequence_[index] == hall_state) {
            return index;
        }
    }
    return hall_sequence_.size();
}

} // namespace mc
