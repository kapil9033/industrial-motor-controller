#include "motor_control/six_step_current_controller.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {

void check(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

mc::SixStepCurrentControllerConfiguration test_configuration()
{
    mc::SixStepCurrentControllerConfiguration configuration{};
    configuration.kp_duty_per_amp = 0.02F;
    configuration.ki_duty_per_amp_second = 0.001F;
    configuration.current_command_limit_a = 0.5F;
    configuration.max_duty_fraction = 0.05F;
    configuration.period_us = 50U;
    configuration.gains_validated = true;
    return configuration;
}

void test_configuration_must_be_validated_and_bounded()
{
    mc::SixStepCurrentController controller;
    auto configuration = test_configuration();
    configuration.gains_validated = false;
    check(!controller.configure(configuration, 0.5F, 0.05F),
          "unvalidated gains cannot configure current control");

    configuration = test_configuration();
    check(!controller.configure(configuration, 0.4F, 0.05F),
          "current command cannot exceed the phase-current limit");
    check(!controller.configure(configuration, 0.5F, 0.04F),
          "configured duty cannot exceed the operating duty limit");

    configuration = test_configuration();
    configuration.kp_duty_per_amp =
        std::numeric_limits<float>::quiet_NaN();
    check(!controller.configure(configuration, 0.5F, 0.05F),
          "non-finite gains cannot configure current control");
}

void test_current_amplitude_maps_to_bounded_duty()
{
    mc::SixStepCurrentController controller;
    check(controller.configure(test_configuration(), 0.5F, 0.05F),
          "validated test configuration is accepted");

    const auto output =
        controller.update(0.2F, 0.0F, 0U, 100U);
    check(output.valid && output.output_enabled &&
              output.duty_fraction > 0.0F &&
              output.duty_fraction <= 0.05F,
          "positive current request produces bounded positive duty");

    const auto zero_request =
        controller.update(0.0F, 0.0F, 0U, 100U);
    check(zero_request.valid && !zero_request.output_enabled &&
              zero_request.duty_fraction == 0.0F,
          "zero current request explicitly leaves output disabled");
}

void test_invalid_requests_and_stale_feedback_fail_closed()
{
    mc::SixStepCurrentController controller;
    check(controller.configure(test_configuration(), 0.5F, 0.05F),
          "validated test configuration is accepted");

    const auto excessive_request =
        controller.update(0.6F, 0.0F, 0U, 100U);
    check(!excessive_request.valid && !excessive_request.output_enabled,
          "current request above its limit is rejected");

    check(controller.configure(test_configuration(), 0.5F, 0.05F),
          "controller requires explicit reconfiguration after a fault");
    const auto stale_feedback =
        controller.update(0.2F, 0.0F, 101U, 100U);
    check(!stale_feedback.valid && !stale_feedback.output_enabled,
          "stale current feedback cannot produce a duty request");

    check(controller.configure(test_configuration(), 0.5F, 0.05F),
          "controller reconfigures after stale feedback");
    const auto over_limit_feedback =
        controller.update(0.2F, 0.6F, 0U, 100U);
    check(!over_limit_feedback.valid &&
              !over_limit_feedback.output_enabled,
          "over-limit measured current cannot produce a duty request");
}

} // namespace

int main()
{
    test_configuration_must_be_validated_and_bounded();
    test_current_amplitude_maps_to_bounded_duty();
    test_invalid_requests_and_stale_feedback_fail_closed();
    std::cout << "PASS: six-step current controller tests\n";
}
