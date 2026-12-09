#include "motor_control/hall_speed_tracker.hpp"

namespace mc {

HallSpeedTracker::HallSpeedTracker(
    HallDecoder::Sequence sequence,
    std::uint32_t transitions_per_revolution,
    std::uint64_t stale_timeout_us) noexcept
    : decoder_(sequence),
      estimator_(transitions_per_revolution, stale_timeout_us)
{
}

HallUpdate HallSpeedTracker::update(
    std::uint8_t raw_state, std::uint64_t timestamp_us) noexcept
{
    const HallUpdate result = decoder_.update(raw_state);
    switch (result) {
    case HallUpdate::Transition:
        (void)estimator_.observe_transition(
            decoder_.snapshot().direction, timestamp_us);
        break;
    case HallUpdate::Unchanged:
        break;
    case HallUpdate::Baseline:
    case HallUpdate::InvalidState:
    case HallUpdate::IllegalTransition:
        estimator_.reset();
        break;
    }
    return result;
}

HallSnapshot HallSpeedTracker::hall_snapshot() const noexcept
{
    return decoder_.snapshot();
}

HallSpeedEstimate HallSpeedTracker::estimate(std::uint64_t now_us) const noexcept
{
    return estimator_.estimate(now_us);
}

void HallSpeedTracker::reset() noexcept
{
    decoder_.reset_baseline();
    estimator_.reset();
}

bool HallSpeedTracker::configuration_valid() const noexcept
{
    return decoder_.mapping_valid() && estimator_.configuration_valid();
}

} // namespace mc
