#pragma once

#include "motor_control/hall_decoder.hpp"
#include "motor_control/hall_speed_estimator.hpp"

#include <cstdint>

namespace mc {

class HallSpeedTracker final {
public:
    HallSpeedTracker(HallDecoder::Sequence sequence,
                     std::uint32_t transitions_per_revolution,
                     std::uint64_t stale_timeout_us) noexcept;

    HallUpdate update(std::uint8_t raw_state,
                      std::uint64_t timestamp_us) noexcept;
    HallSnapshot hall_snapshot() const noexcept;
    HallSpeedEstimate estimate(std::uint64_t now_us) const noexcept;
    void reset() noexcept;
    bool configuration_valid() const noexcept;

private:
    HallDecoder decoder_;
    HallSpeedEstimator estimator_;
};

} // namespace mc
