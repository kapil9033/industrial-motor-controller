#include "motor_control/hall_speed_estimator.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {

void check(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool near(float actual, float expected, float tolerance = 0.1F)
{
    return std::fabs(actual - expected) <= tolerance;
}

void test_forward_and_reverse_speed()
{
    mc::HallSpeedEstimator forward(24U, 100'000U);
    check(forward.configuration_valid(), "valid estimator configuration");
    check(!forward.observe_transition(mc::HallDirection::Forward, 1'000U),
          "first transition establishes a baseline");
    check(forward.observe_transition(mc::HallDirection::Forward, 1'625U),
          "second forward transition produces an estimate");
    const auto forward_estimate = forward.estimate(1'625U);
    check(forward_estimate.valid && near(forward_estimate.rpm, 4'000.0F),
          "24 transitions per revolution at 625 us is 4000 rpm");

    mc::HallSpeedEstimator reverse(24U, 100'000U);
    check(!reverse.observe_transition(mc::HallDirection::Reverse, 2'000U),
          "reverse transition establishes a baseline");
    check(reverse.observe_transition(mc::HallDirection::Reverse, 3'250U),
          "second reverse transition produces an estimate");
    const auto reverse_estimate = reverse.estimate(3'250U);
    check(reverse_estimate.valid && near(reverse_estimate.rpm, -2'000.0F),
          "reverse direction produces a negative speed");
}

void test_direction_change_rebaselines()
{
    mc::HallSpeedEstimator estimator(24U, 100'000U);
    estimator.observe_transition(mc::HallDirection::Forward, 1'000U);
    check(estimator.observe_transition(mc::HallDirection::Forward, 1'625U),
          "forward estimate available before direction change");

    check(!estimator.observe_transition(mc::HallDirection::Reverse, 2'000U),
          "direction change starts a new baseline");
    check(!estimator.estimate(2'000U).valid,
          "old-direction estimate is cleared immediately");
    check(estimator.observe_transition(mc::HallDirection::Reverse, 2'625U),
          "new direction requires a second transition");
    check(near(estimator.estimate(2'625U).rpm, -4'000.0F),
          "new direction is signed correctly");
}

void test_stale_and_long_gap_behavior()
{
    constexpr std::uint64_t timeout_us = 100'000U;
    mc::HallSpeedEstimator estimator(24U, timeout_us);
    estimator.observe_transition(mc::HallDirection::Forward, 10'000U);
    estimator.observe_transition(mc::HallDirection::Forward, 11'000U);

    check(estimator.estimate(11'000U + timeout_us - 1U).valid,
          "estimate remains valid immediately before timeout");
    check(!estimator.estimate(11'000U + timeout_us).valid,
          "estimate expires at timeout");
    check(!estimator.observe_transition(mc::HallDirection::Forward,
                                        11'000U + timeout_us),
          "transition after a long gap re-baselines instead of reporting a false speed");
    check(estimator.observe_transition(mc::HallDirection::Forward,
                                       11'000U + timeout_us + 1'000U),
          "speed becomes valid after a fresh post-timeout interval");
}

void test_invalid_timestamps_directions_and_configuration()
{
    mc::HallSpeedEstimator estimator(24U, 100'000U);
    estimator.observe_transition(mc::HallDirection::Forward, 5'000U);
    check(!estimator.observe_transition(mc::HallDirection::Forward, 4'999U),
          "backward timestamp re-baselines");
    check(!estimator.estimate(4'999U).valid,
          "backward timestamp clears previous estimate");
    check(estimator.observe_transition(mc::HallDirection::Forward, 5'624U),
          "estimator recovers after timestamp re-baseline");
    check(!estimator.estimate(5'623U).valid,
          "a clock reading before the latest transition is invalid");

    check(!estimator.observe_transition(mc::HallDirection::Unknown, 5'700U),
          "unknown direction clears the estimator");
    check(!estimator.estimate(5'700U).valid,
          "unknown direction leaves no valid estimate");

    mc::HallSpeedEstimator no_transitions(0U, 100'000U);
    check(!no_transitions.configuration_valid(),
          "zero transitions per revolution is rejected");
    check(!no_transitions.observe_transition(mc::HallDirection::Forward, 1U),
          "invalid configuration cannot produce a speed");

    mc::HallSpeedEstimator no_timeout(24U, 0U);
    check(!no_timeout.configuration_valid(), "zero stale timeout is rejected");
}

void test_reset_clears_state()
{
    mc::HallSpeedEstimator estimator(24U, 100'000U);
    estimator.observe_transition(mc::HallDirection::Forward, 1'000U);
    estimator.observe_transition(mc::HallDirection::Forward, 1'625U);
    estimator.reset();

    check(!estimator.estimate(1'625U).valid, "reset clears the speed estimate");
    check(!estimator.observe_transition(mc::HallDirection::Forward, 2'000U),
          "first transition after reset establishes a new baseline");
}

} // namespace

int main()
{
    test_forward_and_reverse_speed();
    test_direction_change_rebaselines();
    test_stale_and_long_gap_behavior();
    test_invalid_timestamps_directions_and_configuration();
    test_reset_clears_state();
    std::cout << "PASS: Hall speed estimator tests\n";
}
