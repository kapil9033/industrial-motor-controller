#include "motor_control/pi_controller.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
PIController::PIController(float kp, float ki, float lo, float hi) noexcept
    : kp_(kp), ki_(ki), lo_(lo), hi_(hi) {}
void PIController::reset() noexcept { integral_ = 0.0f; }
float PIController::update(float setpoint, float measurement, float dt_s) noexcept {
    if (!std::isfinite(setpoint) || !std::isfinite(measurement) ||
        !std::isfinite(dt_s) || dt_s <= 0.0f || !std::isfinite(kp_) ||
        !std::isfinite(ki_) || !std::isfinite(lo_) || !std::isfinite(hi_) || lo_ > hi_) {
        reset();
        return 0.0f; // host math fallback; hardware MUST independently gate output
    }
    const float error = setpoint - measurement;
    const float p = kp_ * error;
    const float candidate_integral = integral_ + ki_ * dt_s * error;
    const float tentative = p + candidate_integral;
    if ((tentative <= hi_ || error < 0.0f) && (tentative >= lo_ || error > 0.0f)) {
        integral_ = candidate_integral;
    }
    return std::clamp(p + integral_, lo_, hi_);
}
// TODO: Add finite-output diagnostics, setpoint limiting and fixed/floating-point comparisons.
}
