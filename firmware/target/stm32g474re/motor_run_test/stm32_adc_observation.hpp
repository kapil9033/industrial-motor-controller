#pragma once
#include "application/feedback_loop.hpp"

namespace target {
// Raw, asynchronous, software-triggered ADC1 observations. Not PWM-synchronized.
// No calibrated feedback claim; no GPIO output or timer writes.
class Stm32AdcObservation final {
public:
    bool initialize() noexcept;
    app::RawCurrentFrame poll(std::uint64_t now_us) noexcept;
    bool failed() const noexcept { return failed_; }
private:
    app::RawCurrentFrame frame_{};
    std::uint64_t started_{0};
    unsigned index_{0};
    bool ready_{false},pending_{false},failed_{false};
};
}
