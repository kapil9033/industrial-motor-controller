#include "application/six_step_drive.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"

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

mc::GatePattern pattern(
    bool u_hin, bool u_lin, bool v_hin, bool v_lin, bool w_hin, bool w_lin)
{
    return {{u_hin, u_lin}, {v_hin, v_lin}, {w_hin, w_lin}};
}

mc::CommutationTable test_table()
{
    return {
        {{
            pattern(true, true, false, true, false, false),
            pattern(false, true, true, true, false, false),
            pattern(false, false, true, true, false, true),
            pattern(false, false, false, true, true, true),
            pattern(false, true, false, false, true, true),
            pattern(true, true, false, false, false, true)
        }},
        {{
            pattern(true, true, false, false, false, true),
            pattern(false, true, false, false, true, true),
            pattern(false, false, false, true, true, true),
            pattern(false, false, true, true, false, true),
            pattern(false, true, true, true, false, false),
            pattern(true, true, false, true, false, false)
        }}
    };
}

void test_default_and_pwm_limits()
{
    mc::SixStepCommutator commutator(
        mc::profiles::DB42S03HallProfile::observed_sequence);
    check(!commutator.configured(), "commutation starts unconfigured");
    check(commutator.output_for(6U, mc::CommutationDirection::Forward) ==
              mc::GatePattern::all_off(),
          "unconfigured table stays all off");
    check(!commutator.set_pwm({0U, 0.5F}), "zero PWM frequency rejected");
    check(!commutator.set_pwm({20000U, -0.01F}), "negative duty rejected");
    check(!commutator.set_pwm({20000U, 1.01F}), "duty above one rejected");
    check(!commutator.set_pwm({20000U, std::numeric_limits<float>::quiet_NaN()}),
          "NaN duty rejected");
    check(commutator.set_pwm({20000U, 0.5F}), "bounded PWM accepted");
    check(commutator.pwm_settings().frequency_hz == 20000U &&
              commutator.pwm_settings().duty_cycle == 0.5F,
          "accepted PWM settings retained");
}

void test_configurable_lookup_for_all_hall_states()
{
    const auto sequence = mc::profiles::DB42S03HallProfile::observed_sequence;
    const mc::CommutationTable table = test_table();
    mc::SixStepCommutator commutator(sequence);

    check(mc::SixStepCommutator::is_valid_table(table), "test table is complete");
    check(commutator.configure(table), "explicit test table configures");
    check(commutator.output_for(sequence[0], static_cast<mc::CommutationDirection>(99)) ==
              mc::GatePattern::all_off(), "invalid direction stays all off");
    for (std::size_t index = 0U; index < sequence.size(); ++index) {
        check(commutator.output_for(sequence[index], mc::CommutationDirection::Forward) ==
                  table.forward[index],
              "each valid Hall code uses configured forward entry");
        check(commutator.output_for(sequence[index], mc::CommutationDirection::Reverse) ==
                  table.reverse[index],
              "each valid Hall code uses configured reverse entry");
    }
    check(commutator.output_for(0U, mc::CommutationDirection::Forward) ==
              mc::GatePattern::all_off(),
          "invalid Hall code forces all off");
    check(commutator.output_for(7U, mc::CommutationDirection::Reverse) ==
              mc::GatePattern::all_off(),
          "111 Hall code forces all off");
}

void test_drive_hall_fault_and_shutdown_behavior()
{
    const auto sequence = mc::profiles::DB42S03HallProfile::observed_sequence;
    const mc::CommutationTable table = test_table();
    app::SixStepDrive drive(sequence);

    check(drive.state() == app::DriveState::Disabled, "drive starts disabled");
    check(drive.commanded_pattern() == mc::GatePattern::all_off(),
          "drive starts with all-off request");
    check(!drive.start(true, true, true), "unconfigured drive cannot start");
    check(drive.configure_commutation(table), "drive accepts explicit table");
    check(drive.set_pwm({20000U, 0.4F}), "drive accepts bounded PWM configuration");
    check(!drive.start(true, true, true), "start needs a valid Hall sample");
    check(drive.state() == app::DriveState::FaultLatched,
          "missing Hall sample latches a fault");
    check(drive.clear_fault(true, true), "acknowledged safe reset clears missing Hall fault");

    drive.sample_hall(sequence[0]);
    check(drive.start(true, true, true), "authorized drive starts after valid sample");
    check(drive.state() == app::DriveState::Active, "drive active is a software state");
    check(drive.commanded_pattern() == table.forward[0],
          "startup requests table entry for sampled Hall code");
    check(drive.commanded_duty_cycle() == 0.4F,
          "active software command carries configured duty");

    drive.sample_hall(sequence[1]);
    check(drive.commanded_pattern() == table.forward[1],
          "forward Hall transition advances configured output");
    drive.set_direction(mc::CommutationDirection::Reverse);
    check(drive.commanded_pattern() == table.reverse[1],
          "direction command selects configured reverse entry");
    drive.sample_hall(sequence[0]);
    check(!drive.has_fault(), "legal reverse Hall transition remains fault free");
    check(drive.commanded_pattern() == table.reverse[0],
          "reverse Hall transition uses reverse table entry");

    drive.disable();
    check(drive.state() == app::DriveState::Disabled, "disable leaves drive disabled");
    check(drive.commanded_pattern() == mc::GatePattern::all_off(),
          "disable requests all-off immediately");
    check(drive.commanded_duty_cycle() == 0.0F,
          "disable requests zero PWM duty immediately");

    drive.sample_hall(0U);
    check(drive.state() == app::DriveState::FaultLatched, "invalid Hall latches fault");
    check(drive.has_fault(), "invalid Hall reports fault");
    check(drive.commanded_pattern() == mc::GatePattern::all_off(),
          "invalid Hall requests all-off immediately");
    check(drive.commanded_duty_cycle() == 0.0F,
          "invalid Hall requests zero PWM duty immediately");

    app::SixStepDrive skipped(sequence);
    check(skipped.configure_commutation(table), "second drive configures");
    check(skipped.set_pwm({20000U, 0.4F}), "second drive configures PWM");
    skipped.sample_hall(sequence[0]);
    check(skipped.start(true, true, true), "second drive starts");
    skipped.sample_hall(sequence[2]);
    check(skipped.state() == app::DriveState::FaultLatched,
          "unexpected Hall transition latches fault");
    check(skipped.commanded_pattern() == mc::GatePattern::all_off(),
          "unexpected transition requests all-off");
}

void test_contract_hardening()
{
    const auto sequence = mc::profiles::DB42S03HallProfile::observed_sequence;
    const auto table = test_table();
    auto invalid = table;
    invalid.forward[0] = pattern(true, false, false, false, false, true);
    check(!mc::SixStepCommutator::is_valid_table(invalid), "conflicting phase rejected");
    invalid = table;
    invalid.reverse[0] = pattern(true, true, true, true, false, false);
    check(!mc::SixStepCommutator::is_valid_table(invalid), "duplicate source rejected");
    invalid = table;
    invalid.forward[0] = mc::GatePattern::all_off();
    check(!mc::SixStepCommutator::is_valid_table(invalid), "all-off entry rejected");

    app::SixStepDrive a(sequence), b(sequence);
    check(a.configure_commutation(table), "a table");
    a.sample_hall(sequence[0]);
    check(!a.start(true, true, true), "missing PWM cannot start");
    check(a.state() == app::DriveState::Disabled, "missing PWM leaves disabled");
    check(a.set_pwm({20000U, 0.4F}), "a PWM");
    check(a.start(true, true, true), "a start");
    check(b.configure_commutation(table), "b table");
    check(b.set_pwm({20000U, 0.4F}), "b PWM");
    b.sample_hall(sequence[0]);
    check(b.start(true, true, true), "b start");
    check(!a.start(false, true, true), "failed restart authorization");
    check(a.state() == app::DriveState::Disabled &&
          a.commanded_pattern() == mc::GatePattern::all_off(), "failed restart stops a");
    check(b.state() == app::DriveState::Active, "b independent");
    check(a.start(true, true, true), "a restart");
    a.set_direction(static_cast<mc::CommutationDirection>(99));
    check(a.state() == app::DriveState::Disabled, "invalid direction stops");
    check(a.commanded_duty_cycle() == 0.0F, "invalid direction zero duty");
    check(a.start(true, true, true), "a restart after invalid direction");
    check(!a.configure_commutation(invalid), "bad table rejected while active");
    check(a.state() == app::DriveState::Disabled &&
          a.commanded_pattern() == mc::GatePattern::all_off(), "bad table stops");
    check(a.configure_commutation(table), "restore table");
    check(a.start(true, true, true), "restart after valid table");
    check(a.set_pwm({20000U, 0.2F}), "valid PWM update");
    check(a.state() == app::DriveState::Disabled, "PWM update requires restart");
    check(a.start(true, true, true), "restart after PWM");
    check(!a.set_pwm({0U, 0.2F}), "bad PWM rejected");
    check(a.state() == app::DriveState::Disabled && a.commanded_duty_cycle() == 0.0F,
          "bad PWM stops");
    check(b.state() == app::DriveState::Active, "b remains independent");
}

} // namespace

int main()
{
    test_default_and_pwm_limits();
    test_configurable_lookup_for_all_hall_states();
    test_drive_hall_fault_and_shutdown_behavior();
    test_contract_hardening();
    std::cout << "PASS: six-step commutation and drive tests\n";
}
