#pragma once
#include "motor_control/pi_controller.hpp"
namespace mc {
class VelocityController {
public:
    VelocityController(float kp, float ki, float max_current_a) noexcept;
    float commanded_iq_a(float target_rad_s, float measured_rad_s, float dt_s) noexcept;
    void reset() noexcept;
private:
    PIController pi_;
};
// TODO: Implement motion limits, feedforward and speed measurement filtering.
}
