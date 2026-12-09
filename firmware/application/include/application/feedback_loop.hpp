#pragma once
#include "application/motor_run_configuration.hpp"
#include "motor_control/velocity_controller.hpp"
#include <array>
#include <cstdint>

namespace app {
// Raw ADC observations are never equivalent to calibrated current feedback.
struct RawCurrentFrame {
    std::array<std::uint16_t,3> code{};
    std::uint64_t timestamp_us{0};
    bool valid{false};
    // True only for a sample acquired in the verified PWM measurement window.
    // The existing software-triggered ADC observer never sets this field.
    bool pwm_synchronized{false};
};
struct CalibratedCurrentFrame {
    std::array<float,3> phase_a{};
    float amplitude_a{0};
    bool valid{false};
};
CalibratedCurrentFrame calibrate_current(const RawCurrentFrame& raw,
    const CurrentSenseConfiguration& config) noexcept;

enum class FeedbackStatus : std::uint8_t {
    Unconfigured, Waiting, Ready, InvalidFeedback, LimitExceeded, TimingFault
};
struct FeedbackLoopResult {
    FeedbackStatus status{FeedbackStatus::Unconfigured};
    float current_request_a{0};
    float planned_duty{0};
    static constexpr bool physical_output_authorized=false;
};

// Calculation-only cascade, no PWM or authorization interface.
// Caller supplies timestamps and independently calibrated, synchronized samples.
class FeedbackLoop final {
public:
    explicit FeedbackLoop(const StagedMotorRunConfiguration& config) noexcept;
    FeedbackLoopResult update(float requested_rpm, mc::HallSpeedEstimate speed,
        const RawCurrentFrame& raw, std::uint64_t now_us) noexcept;
    FeedbackLoopResult status() const noexcept { return result_; }
private:
    FeedbackLoopResult trip(FeedbackStatus status) noexcept;
    StagedMotorRunConfiguration config_;
    mc::VelocityController speed_;
    mc::SixStepCurrentController current_;
    FeedbackLoopResult result_{};
    bool ready_{false}, sampled_{false};
    std::uint64_t last_current_{0},last_speed_{0},last_sample_{0};
    float ramped_rpm_{0};
};
}
