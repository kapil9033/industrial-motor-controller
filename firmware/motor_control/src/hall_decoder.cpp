#include "motor_control/hall_decoder.hpp"

#include <cstddef>

namespace mc {

HallDecoder::HallDecoder(Sequence forward_sequence) noexcept
    : sequence_(forward_sequence),
      mapping_valid_(is_valid_sequence(sequence_))
{
}

HallUpdate HallDecoder::update(std::uint8_t state) noexcept
{
    state_ = state;

    if (!mapping_valid_ || !is_valid_state(state)) {
        state_valid_ = false;
        has_previous_state_ = false;
        direction_ = HallDirection::Unknown;
        increment_saturating(error_count_);
        return HallUpdate::InvalidState;
    }

    state_valid_ = true;
    if (!has_previous_state_) {
        previous_state_ = state;
        has_previous_state_ = true;
        direction_ = HallDirection::Unknown;
        return HallUpdate::Baseline;
    }

    if (state == previous_state_) {
        return HallUpdate::Unchanged;
    }

    std::size_t previous_index = 0U;
    std::size_t current_index = 0U;
    for (std::size_t i = 0U; i < sequence_.size(); ++i) {
        if (sequence_[i] == previous_state_) {
            previous_index = i;
        }
        if (sequence_[i] == state) {
            current_index = i;
        }
    }

    const std::size_t next_index = (previous_index + 1U) % sequence_.size();
    const std::size_t reverse_index =
        (previous_index + sequence_.size() - 1U) % sequence_.size();

    previous_state_ = state;
    if (current_index == next_index) {
        direction_ = HallDirection::Forward;
        increment_saturating(transition_count_);
        return HallUpdate::Transition;
    }
    if (current_index == reverse_index) {
        direction_ = HallDirection::Reverse;
        increment_saturating(transition_count_);
        return HallUpdate::Transition;
    }

    increment_saturating(error_count_);
    direction_ = HallDirection::Unknown;
    return HallUpdate::IllegalTransition;
}

void HallDecoder::reset_baseline() noexcept
{
    has_previous_state_ = false;
    direction_ = HallDirection::Unknown;
}

HallSnapshot HallDecoder::snapshot() const noexcept
{
    return HallSnapshot{
        state_,
        state_valid_ && mapping_valid_,
        transition_count_,
        direction_,
        error_count_
    };
}

bool HallDecoder::mapping_valid() const noexcept
{
    return mapping_valid_;
}

bool HallDecoder::is_valid_state(std::uint8_t state) noexcept
{
    return state > 0U && state < 7U;
}

bool HallDecoder::is_valid_sequence(const Sequence& sequence) noexcept
{
    std::uint8_t seen = 0U;
    for (const std::uint8_t state : sequence) {
        if (!is_valid_state(state)) {
            return false;
        }
        const auto mask = static_cast<std::uint8_t>(1U << state);
        if ((seen & mask) != 0U) {
            return false;
        }
        seen = static_cast<std::uint8_t>(seen | mask);
    }
    if (seen != 0x7EU) {
        return false;
    }

    for (std::size_t i = 0U; i < sequence.size(); ++i) {
        const std::size_t next = (i + 1U) % sequence.size();
        const std::uint8_t changed =
            static_cast<std::uint8_t>(sequence[i] ^ sequence[next]);
        if (changed == 0U || (changed & (changed - 1U)) != 0U) {
            return false;
        }
    }
    return true;
}

void HallDecoder::increment_saturating(std::uint32_t& value) noexcept
{
    if (value != UINT32_MAX) {
        ++value;
    }
}

} // namespace mc
