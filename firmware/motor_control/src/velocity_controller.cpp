#include "motor_control/velocity_controller.hpp"
#include "motor_control/finite.hpp"

namespace mc {

namespace {

constexpr float kRadiansPerSecondPerRpm = 0.10471975511965977F;

} // namespace

VelocityController::VelocityController(float kp, float ki, float maximum_a) noexcept
    : pi_(kp, ki, -mc::magnitude(maximum_a), mc::magnitude(maximum_a)),
      configuration_valid_(mc::is_finite(kp) && mc::is_finite(ki) &&
                           mc::is_finite(maximum_a))
{
}

float VelocityController::commanded_iq_a(float target, float measured, float dt_s) noexcept {
    return pi_.update(target, measured, dt_s);
}

VelocityControllerOutput VelocityController::update_from_hall(
    float target_rad_s, HallSpeedEstimate measured_speed, float dt_s) noexcept
{
    if (!configuration_valid_ || !measured_speed.valid ||
        !mc::is_finite(measured_speed.rpm) || !mc::is_finite(target_rad_s) ||
        !mc::is_finite(dt_s) || dt_s <= 0.0F) {
        reset();
        return {};
    }

    const float measured_rad_s = measured_speed.rpm * kRadiansPerSecondPerRpm;
    if (!mc::is_finite(measured_rad_s)) {
        reset();
        return {};
    }

    const float iq_command_a = commanded_iq_a(target_rad_s, measured_rad_s, dt_s);
    if (!mc::is_finite(iq_command_a)) {
        reset();
        return {};
    }

    return VelocityControllerOutput{iq_command_a, true};
}

void VelocityController::reset() noexcept
{
    pi_.reset();
}

bool VelocityController::configuration_valid() const noexcept
{
    return configuration_valid_;
}

// TODO: Add slew-rate and acceleration constraints.
}
