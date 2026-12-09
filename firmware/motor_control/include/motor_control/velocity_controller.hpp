#pragma once

#include "motor_control/hall_speed_estimator.hpp"
#include "motor_control/pi_controller.hpp"

namespace mc {

struct VelocityControllerOutput final {
    float iq_command_a{0.0F};
    bool valid{false};
};

class VelocityController {
public:
    VelocityController(float kp, float ki, float max_current_a) noexcept;
    float commanded_iq_a(float target_rad_s, float measured_rad_s, float dt_s) noexcept;
    VelocityControllerOutput update_from_hall(
        float target_rad_s, HallSpeedEstimate measured_speed, float dt_s) noexcept;
    void reset() noexcept;
    bool configuration_valid() const noexcept;
private:
    PIController pi_;
    bool configuration_valid_{false};
};

// TODO: Implement motion limits, feedforward and speed measurement filtering.
}
