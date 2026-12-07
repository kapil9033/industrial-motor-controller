#include "motor_control/pi_controller.hpp"
#include "motor_control/finite.hpp"

#include <algorithm>

namespace mc {
PIController::PIController(float kp, float ki, float lo, float hi) noexcept
    : kp_(kp), ki_(ki), lo_(lo), hi_(hi) {}
void PIController::reset() noexcept { integral_ = 0.0f; }
float PIController::update(float setpoint, float measurement, float dt_s) noexcept {
    if (!is_finite(setpoint) || !is_finite(measurement) ||
        !is_finite(dt_s) || dt_s <= 0.0f || !is_finite(kp_) ||
        !is_finite(ki_) || !is_finite(lo_) || !is_finite(hi_) || lo_ > hi_) {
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
