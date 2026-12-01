#include "motor_control/hall_speed_tracker.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"
#include "motor_control/velocity_controller.hpp"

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

bool near(float actual, float expected, float tolerance = 0.001F)
{
    return std::fabs(actual - expected) <= tolerance;
}

void test_tracker_reading_drives_velocity_pi()
{
    mc::HallSpeedTracker tracker(
        mc::profiles::DB42S03HallProfile::observed_sequence, 24U, 100'000U);
    tracker.update(6U, 1'000U);
    tracker.update(2U, 1'625U);
    tracker.update(3U, 2'250U);

    const mc::HallSpeedEstimate speed = tracker.estimate(2'250U);
    check(speed.valid && near(speed.rpm, 4'000.0F),
          "tracker provides a valid signed RPM reading");

    mc::VelocityController controller(0.01F, 0.0F, 50.0F);
    const auto output = controller.update_from_hall(500.0F, speed, 0.01F);
    constexpr float radians_per_second_per_rpm = 0.10471975511965977F;
    const float expected =
        (500.0F - speed.rpm * radians_per_second_per_rpm) * 0.01F;
    check(output.valid && near(output.iq_command_a, expected),
          "velocity controller converts signed RPM to rad/s before PI control");
}

void test_invalid_and_stale_feedback_zeroes_and_resets_output()
{
    mc::HallSpeedTracker tracker(
        mc::profiles::DB42S03HallProfile::observed_sequence, 24U, 100'000U);
    tracker.update(6U, 1'000U);
    tracker.update(2U, 1'625U);
    tracker.update(3U, 2'250U);
    const mc::HallSpeedEstimate speed = tracker.estimate(2'250U);
    constexpr float radians_per_second_per_rpm = 0.10471975511965977F;
    const float measured_rad_s = speed.rpm * radians_per_second_per_rpm;

    mc::VelocityController controller(0.0F, 1.0F, 50.0F);
    const auto accumulated =
        controller.update_from_hall(measured_rad_s + 10.0F, speed, 0.1F);
    check(accumulated.valid && accumulated.iq_command_a > 0.0F,
          "valid feedback updates the PI integral");

    const mc::HallSpeedEstimate stale = tracker.estimate(102'250U);
    check(!stale.valid, "tracker marks the timed-out speed sample invalid");
    const auto rejected = controller.update_from_hall(measured_rad_s, stale, 0.1F);
    check(!rejected.valid && rejected.iq_command_a == 0.0F,
          "stale feedback produces no current demand");

    const auto recovered =
        controller.update_from_hall(measured_rad_s, speed, 0.1F);
    check(recovered.valid && near(recovered.iq_command_a, 0.0F),
          "invalid feedback reset prevents stale integral demand");
}

void test_invalid_inputs_and_configuration_are_rejected()
{
    mc::VelocityController controller(1.0F, 0.0F, 5.0F);
    const mc::HallSpeedEstimate invalid{};
    const auto invalid_speed = controller.update_from_hall(1.0F, invalid, 0.1F);
    check(!invalid_speed.valid && invalid_speed.iq_command_a == 0.0F,
          "invalid Hall estimate is rejected");

    const mc::HallSpeedEstimate not_finite{
        std::numeric_limits<float>::quiet_NaN(), true
    };
    const auto nonfinite_speed =
        controller.update_from_hall(1.0F, not_finite, 0.1F);
    check(!nonfinite_speed.valid && nonfinite_speed.iq_command_a == 0.0F,
          "non-finite Hall speed is rejected");

    const auto invalid_dt = controller.update_from_hall(
        1.0F, mc::HallSpeedEstimate{0.0F, true}, 0.0F);
    check(!invalid_dt.valid && invalid_dt.iq_command_a == 0.0F,
          "invalid sample period is rejected");

    mc::VelocityController invalid_config(
        std::numeric_limits<float>::quiet_NaN(), 0.0F, 5.0F);
    check(!invalid_config.configuration_valid(),
          "non-finite controller configuration is detected");
    const auto rejected_config = invalid_config.update_from_hall(
        1.0F, mc::HallSpeedEstimate{0.0F, true}, 0.1F);
    check(!rejected_config.valid && rejected_config.iq_command_a == 0.0F,
          "invalid controller configuration produces no current demand");
}

} // namespace

int main()
{
    test_tracker_reading_drives_velocity_pi();
    test_invalid_and_stale_feedback_zeroes_and_resets_output();
    test_invalid_inputs_and_configuration_are_rejected();
    std::cout << "PASS: Hall-to-velocity host path tests\n";
}
