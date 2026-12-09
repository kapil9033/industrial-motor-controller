#pragma once

#include "motor_control/pi_controller.hpp"

#include <cstdint>

namespace mc {

struct SixStepCurrentControllerConfiguration final {
    float kp_duty_per_amp{0.0F};
    float ki_duty_per_amp_second{0.0F};
    float current_command_limit_a{0.0F};
    float max_duty_fraction{0.0F};
    std::uint32_t period_us{0U};
    bool gains_validated{false};

    bool complete(float phase_current_limit_a,
                  float max_duty_limit_fraction) const noexcept;
};

struct CurrentAmplitudeDutyOutput final {
    float duty_fraction{0.0F};
    bool valid{false};
    bool output_enabled{false};
};

// Current magnitude is nonnegative; commutation direction is controlled elsewhere.
class SixStepCurrentController final {
public:
    bool configure(const SixStepCurrentControllerConfiguration& configuration,
                   float phase_current_limit_a,
                   float max_duty_limit_fraction) noexcept;
    CurrentAmplitudeDutyOutput update(
        float current_command_a, float measured_current_amplitude_a,
        std::uint32_t measurement_age_us,
        std::uint32_t feedback_timeout_us) noexcept;
    void reset() noexcept;

private:
    SixStepCurrentControllerConfiguration configuration_{};
    PIController controller_{0.0F, 0.0F, 0.0F, 0.0F};
    float phase_current_limit_a_{0.0F};
    bool configured_{false};
};

} // namespace mc
