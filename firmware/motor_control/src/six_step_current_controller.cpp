#include "motor_control/six_step_current_controller.hpp"
#include "motor_control/finite.hpp"

namespace mc {

bool SixStepCurrentControllerConfiguration::complete(
    float phase_current_limit_a, float max_duty_limit_fraction) const noexcept
{
    return mc::is_finite(kp_duty_per_amp) &&
           mc::is_finite(ki_duty_per_amp_second) &&
           kp_duty_per_amp >= 0.0F && ki_duty_per_amp_second >= 0.0F &&
           (kp_duty_per_amp > 0.0F || ki_duty_per_amp_second > 0.0F) &&
           mc::is_finite(current_command_limit_a) &&
           current_command_limit_a > 0.0F &&
           mc::is_finite(phase_current_limit_a) &&
           phase_current_limit_a > 0.0F &&
           current_command_limit_a <= phase_current_limit_a &&
           mc::is_finite(max_duty_fraction) && max_duty_fraction > 0.0F &&
           max_duty_fraction <= 1.0F &&
           mc::is_finite(max_duty_limit_fraction) &&
           max_duty_limit_fraction > 0.0F &&
           max_duty_fraction <= max_duty_limit_fraction &&
           period_us > 0U && gains_validated;
}

bool SixStepCurrentController::configure(
    const SixStepCurrentControllerConfiguration& configuration,
    float phase_current_limit_a, float max_duty_limit_fraction) noexcept
{
    reset();
    if (!configuration.complete(phase_current_limit_a,
                                max_duty_limit_fraction)) {
        return false;
    }

    configuration_ = configuration;
    phase_current_limit_a_ = phase_current_limit_a;
    controller_ = PIController{
        configuration.kp_duty_per_amp,
        configuration.ki_duty_per_amp_second,
        0.0F,
        configuration.max_duty_fraction};
    configured_ = true;
    return true;
}

CurrentAmplitudeDutyOutput SixStepCurrentController::update(
    float current_command_a, float measured_current_amplitude_a,
    std::uint32_t measurement_age_us,
    std::uint32_t feedback_timeout_us) noexcept
{
    if (!configured_ || !mc::is_finite(current_command_a) ||
        current_command_a < 0.0F ||
        current_command_a > configuration_.current_command_limit_a) {
        reset();
        return {};
    }

    if (current_command_a == 0.0F) {
        controller_.reset();
        return {0.0F, true, false};
    }

    if (!mc::is_finite(measured_current_amplitude_a) ||
        measured_current_amplitude_a < 0.0F ||
        measured_current_amplitude_a > phase_current_limit_a_ ||
        feedback_timeout_us == 0U ||
        measurement_age_us > feedback_timeout_us) {
        reset();
        return {};
    }

    const float dt_s =
        static_cast<float>(configuration_.period_us) / 1'000'000.0F;
    const float duty_fraction = controller_.update(
        current_command_a, measured_current_amplitude_a, dt_s);
    if (!mc::is_finite(duty_fraction) || duty_fraction < 0.0F ||
        duty_fraction > configuration_.max_duty_fraction) {
        reset();
        return {};
    }

    return {duty_fraction, true, duty_fraction > 0.0F};
}

void SixStepCurrentController::reset() noexcept
{
    controller_.reset();
    configuration_ = {};
    phase_current_limit_a_ = 0.0F;
    configured_ = false;
}

} // namespace mc
