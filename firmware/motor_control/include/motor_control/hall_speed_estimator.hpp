#pragma once

#include "motor_control/hall_decoder.hpp"

#include <cstdint>

namespace mc {

struct HallSpeedEstimate final {
    float rpm{0.0F};
    bool valid{false};
};

class HallSpeedEstimator final {
public:
    HallSpeedEstimator(std::uint32_t transitions_per_revolution,
                       std::uint64_t stale_timeout_us) noexcept;

    // Call once per legal Hall transition with a monotonic microsecond timestamp.
    bool observe_transition(HallDirection direction,
                            std::uint64_t timestamp_us) noexcept;
    HallSpeedEstimate estimate(std::uint64_t now_us) const noexcept;
    void reset() noexcept;
    bool configuration_valid() const noexcept;

private:
    std::uint32_t transitions_per_revolution_{0U};
    std::uint64_t stale_timeout_us_{0U};
    std::uint64_t last_transition_us_{0U};
    float rpm_{0.0F};
    HallDirection direction_{HallDirection::Unknown};
    bool configuration_valid_{false};
    bool has_previous_transition_{false};
    bool has_estimate_{false};
};

} // namespace mc
