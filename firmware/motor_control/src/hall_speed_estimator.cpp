#include "motor_control/hall_speed_estimator.hpp"

#include "motor_control/finite.hpp"

namespace mc {

namespace {

constexpr float kMicrosecondsPerMinute = 60'000'000.0F;

} // namespace

HallSpeedEstimator::HallSpeedEstimator(
    std::uint32_t transitions_per_revolution,
    std::uint64_t stale_timeout_us) noexcept
    : transitions_per_revolution_(transitions_per_revolution),
      stale_timeout_us_(stale_timeout_us),
      configuration_valid_(transitions_per_revolution > 0U &&
                           stale_timeout_us > 0U)
{
}

bool HallSpeedEstimator::observe_transition(
    HallDirection direction, std::uint64_t timestamp_us) noexcept
{
    if (!configuration_valid_ || direction == HallDirection::Unknown) {
        reset();
        return false;
    }

    if (!has_previous_transition_) {
        last_transition_us_ = timestamp_us;
        direction_ = direction;
        has_previous_transition_ = true;
        return false;
    }

    if (timestamp_us <= last_transition_us_ || direction != direction_) {
        last_transition_us_ = timestamp_us;
        direction_ = direction;
        has_estimate_ = false;
        rpm_ = 0.0F;
        return false;
    }

    const std::uint64_t elapsed_us = timestamp_us - last_transition_us_;
    last_transition_us_ = timestamp_us;
    if (elapsed_us >= stale_timeout_us_) {
        has_estimate_ = false;
        rpm_ = 0.0F;
        return false;
    }

    const float denominator =
        static_cast<float>(transitions_per_revolution_) *
        static_cast<float>(elapsed_us);
    const float magnitude_rpm = kMicrosecondsPerMinute / denominator;
    if (!mc::is_finite(magnitude_rpm) || magnitude_rpm <= 0.0F) {
        has_estimate_ = false;
        rpm_ = 0.0F;
        return false;
    }

    rpm_ = direction == HallDirection::Forward
               ? magnitude_rpm
               : -magnitude_rpm;
    direction_ = direction;
    has_estimate_ = true;
    return true;
}

HallSpeedEstimate HallSpeedEstimator::estimate(std::uint64_t now_us) const noexcept
{
    if (!configuration_valid_ || !has_estimate_ ||
        now_us < last_transition_us_ ||
        now_us - last_transition_us_ >= stale_timeout_us_) {
        return {};
    }

    return HallSpeedEstimate{rpm_, true};
}

void HallSpeedEstimator::reset() noexcept
{
    last_transition_us_ = 0U;
    rpm_ = 0.0F;
    direction_ = HallDirection::Unknown;
    has_previous_transition_ = false;
    has_estimate_ = false;
}

bool HallSpeedEstimator::configuration_valid() const noexcept
{
    return configuration_valid_;
}

} // namespace mc
