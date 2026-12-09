#include "motor_control/hall_speed_tracker.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"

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

using Tracker = mc::HallSpeedTracker;
using Update = mc::HallUpdate;
using Direction = mc::HallDirection;
using Profile = mc::profiles::DB42S03HallProfile;

void test_observed_forward_and_reverse_sequence()
{
    Tracker tracker(Profile::observed_sequence, 24U, 100'000U);
    check(tracker.configuration_valid(), "DB42S03 tracker config is valid");

    check(tracker.update(6U, 1'000U) == Update::Baseline,
          "first sample establishes Hall baseline");
    check(tracker.update(2U, 1'625U) == Update::Transition,
          "first legal transition establishes speed timing baseline");
    check(!tracker.estimate(1'625U).valid,
          "one transition does not yet produce speed");
    check(tracker.update(3U, 2'250U) == Update::Transition,
          "second legal transition produces a speed interval");
    check(near(tracker.estimate(2'250U).rpm, 4'000.0F),
          "observed forward order yields positive speed");

    check(tracker.update(2U, 2'875U) == Update::Transition,
          "first reverse transition is accepted");
    check(!tracker.estimate(2'875U).valid,
          "direction change invalidates the previous estimate");
    check(tracker.update(6U, 3'500U) == Update::Transition,
          "second reverse transition establishes a new interval");
    check(near(tracker.estimate(3'500U).rpm, -4'000.0F),
          "reverse order yields negative speed");
}

void test_invalid_and_illegal_events_clear_estimate()
{
    Tracker invalid_tracker(Profile::observed_sequence, 24U, 100'000U);
    invalid_tracker.update(6U, 1'000U);
    invalid_tracker.update(2U, 1'625U);
    invalid_tracker.update(3U, 2'250U);
    check(invalid_tracker.estimate(2'250U).valid,
          "speed exists before invalid Hall state");
    check(invalid_tracker.update(0U, 2'300U) == Update::InvalidState,
          "invalid Hall state is reported");
    check(!invalid_tracker.estimate(2'300U).valid,
          "invalid Hall state clears the speed estimate");

    check(invalid_tracker.update(6U, 3'000U) == Update::Baseline,
          "valid state after invalid input re-establishes decoder baseline");
    invalid_tracker.update(2U, 3'625U);
    invalid_tracker.update(3U, 4'250U);
    check(invalid_tracker.estimate(4'250U).valid,
          "estimation resumes after fresh legal transitions");

    Tracker illegal_tracker(Profile::observed_sequence, 24U, 100'000U);
    illegal_tracker.update(6U, 1'000U);
    illegal_tracker.update(2U, 1'625U);
    illegal_tracker.update(3U, 2'250U);
    check(illegal_tracker.estimate(2'250U).valid,
          "speed exists before skipped Hall state");
    check(illegal_tracker.update(5U, 2'300U) == Update::IllegalTransition,
          "skipped Hall state is reported");
    check(!illegal_tracker.estimate(2'300U).valid,
          "illegal transition clears the speed estimate");
    check(illegal_tracker.update(4U, 2'925U) == Update::Transition,
          "legal tracking resumes from the decoder's new state");
    check(!illegal_tracker.estimate(2'925U).valid,
          "first transition after an illegal event only seeds timing");
    illegal_tracker.update(6U, 3'550U);
    check(illegal_tracker.estimate(3'550U).valid,
          "second clean transition after an illegal event restores speed");
}

void test_unchanged_samples_timeout_and_manual_reset()
{
    Tracker tracker(Profile::observed_sequence, 24U, 10'000U);
    tracker.update(6U, 1'000U);
    tracker.update(2U, 1'625U);
    tracker.update(3U, 2'250U);
    check(tracker.update(3U, 3'000U) == Update::Unchanged,
          "repeated Hall sample does not count as a transition");
    check(tracker.estimate(3'000U).valid,
          "unchanged sample preserves a fresh speed estimate");
    check(!tracker.estimate(12'250U).valid,
          "speed estimate expires at the configured timeout");

    tracker.reset();
    check(!tracker.estimate(3'000U).valid,
          "manual reset clears the speed estimate");
    check(tracker.update(1U, 4'000U) == Update::Baseline,
          "manual reset also resets the decoder baseline");
}

void test_invalid_configuration()
{
    Tracker invalid_sequence({{1U, 2U, 3U, 4U, 5U, 6U}},
                             24U, 100'000U);
    check(!invalid_sequence.configuration_valid(),
          "invalid Hall sequence invalidates tracker configuration");

    Tracker invalid_speed(Profile::observed_sequence, 0U, 100'000U);
    check(!invalid_speed.configuration_valid(),
          "zero transitions per revolution invalidates tracker configuration");
}

} // namespace

int main()
{
    test_observed_forward_and_reverse_sequence();
    test_invalid_and_illegal_events_clear_estimate();
    test_unchanged_samples_timeout_and_manual_reset();
    test_invalid_configuration();
    std::cout << "PASS: Hall speed tracker tests\n";
}
