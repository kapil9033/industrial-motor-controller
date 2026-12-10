#pragma once
#include "application/feedback_loop.hpp"
#include "application/idle_adc_burst.hpp"

namespace target {
// Raw, asynchronous, software-triggered ADC1 observations. Not PWM-synchronized.
// No calibrated feedback claim; normal poll never writes timer registers.
struct IdleAdcBurstResult {
    // 0 not attempted, 1 complete, 2 prerequisites, 3 readback,
    // 4 timeout, 5 overrun, 6 sequence/interval error, 7 restore failure.
    std::uint32_t status{0}, restored{0}, adc_cfgr{0}, tim1_cr2{0};
    app::IdleAdcBurst stats{};
};
class Stm32AdcObservation final {
public:
    bool initialize() noexcept;
    IdleAdcBurstResult run_idle_timer_burst() noexcept;
    app::RawCurrentFrame poll(std::uint64_t now_us) noexcept;
    bool failed() const noexcept { return failed_; }
private:
    app::RawCurrentFrame frame_{};
    std::uint64_t started_{0};
    unsigned index_{0};
    bool ready_{false},pending_{false},failed_{false};
};
}
