#pragma once
namespace mc {
class PIController {
public:
    PIController(float kp, float ki, float min_output, float max_output) noexcept;
    float update(float setpoint, float measurement, float dt_s) noexcept;
    void reset() noexcept;
private:
    float kp_, ki_, lo_, hi_, integral_{0.0f};
};
// TODO: Validate controller gains against actual plant and sampling period.
// TODO: Extend anti-windup strategy for current-loop voltage-vector saturation.
}
