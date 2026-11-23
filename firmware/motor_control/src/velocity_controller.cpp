#include "motor_control/velocity_controller.hpp"
#include <cmath>
namespace mc {
VelocityController::VelocityController(float kp, float ki, float maximum_a) noexcept
    : pi_(kp, ki, -std::fabs(maximum_a), std::fabs(maximum_a)) {}
float VelocityController::commanded_iq_a(float target, float measured, float dt_s) noexcept {
    return pi_.update(target, measured, dt_s);
}
void VelocityController::reset() noexcept { pi_.reset(); }
// TODO: Add slew-rate and acceleration constraints, explicit invalid-sensor handling.
}
