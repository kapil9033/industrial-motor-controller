#include "application/motor_run_executor.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"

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

mc::CommutationTable synthetic_table()
{
    const mc::GatePattern a{{true, true}, {false, false}, {false, true}};
    const mc::GatePattern b{{true, true}, {false, true}, {false, false}};
    const mc::GatePattern c{{false, true}, {false, false}, {true, true}};
    const mc::GatePattern d{{false, false}, {false, true}, {true, true}};
    const mc::GatePattern e{{false, false}, {true, true}, {false, true}};
    const mc::GatePattern f{{false, true}, {true, true}, {false, false}};
    return {{{a, b, c, d, e, f}}, {{f, e, d, c, b, a}}};
}

app::MotorRunPrerequisites valid_prerequisites()
{
    return {true, true, true, true, true, true, true, true, true, true};
}

class FakePwm final : public platform::IPwm {
public:
    bool force_disabled() noexcept override
    {
        ++disable_calls;
        if (!disable_succeeds) {
            return false;
        }
        active = false;
        return true;
    }

    bool apply(const mc::GatePattern& next_pattern,
               mc::PwmSettings next_settings) noexcept override
    {
        ++apply_calls;
        if (!apply_succeeds) {
            return false;
        }
        pattern = next_pattern;
        settings = next_settings;
        active = true;
        return true;
    }

    bool disable_succeeds{true};
    bool apply_succeeds{true};
    bool active{false};
    unsigned disable_calls{0U};
    unsigned apply_calls{0U};
    mc::GatePattern pattern{};
    mc::PwmSettings settings{};
};

class FakeFaultInput final : public platform::IFaultInput {
public:
    bool hardware_trip_active() const noexcept override { return active; }
    bool active{false};
};

void test_hall_to_output_and_stop()
{
    const auto sequence = mc::profiles::DB42S03HallProfile::observed_sequence;
    const auto table = synthetic_table();
    app::SixStepDrive drive(sequence);
    FakePwm output;
    FakeFaultInput fault_input;
    app::MotorRunExecutor executor(drive, output, fault_input);

    check(output.disable_calls == 1U && !output.active,
          "executor disables output during construction");
    check(executor.configure_commutation(table), "synthetic table configured");
    check(executor.set_pwm({20000U, 0.25F}), "bounded PWM configured");
    executor.sample_hall(sequence[0]);
    check(!executor.start(true, true, true), "unarmed drive is rejected");
    check(output.apply_calls == 0U && !output.active,
          "unarmed drive never dispatches output");

    check(executor.arm_motor_run(valid_prerequisites()), "prerequisites arm drive");
    check(executor.start(true, true, true), "armed drive starts");
    check(executor.output_command_state() ==
                  app::MotorOutputCommandState::ActiveCommanded &&
              output.active,
          "successful start is dispatched to output");
    check(output.pattern == table.forward[0] &&
              output.settings.frequency_hz == 20000U &&
              output.settings.duty_cycle == 0.25F,
          "output receives current Hall pattern and configured PWM");

    const unsigned same_sector_apply_count = output.apply_calls;
    executor.sample_hall(sequence[0]);
    check(output.apply_calls == same_sector_apply_count,
          "unchanged Hall sample does not resend output");

    executor.sample_hall(sequence[1]);
    check(output.apply_calls == same_sector_apply_count + 1U &&
              output.pattern == table.forward[1],
          "legal Hall transition applies the next sector");

    check(executor.stop(), "stop confirms output-disable command");
    check(executor.output_command_state() ==
                  app::MotorOutputCommandState::DisabledCommanded &&
              !output.active,
          "stop leaves output disabled");
    check(!executor.start(true, true, true),
          "stop requires a fresh Hall sample before restart");
    executor.sample_hall(sequence[1]);
    check(executor.start(true, true, true),
          "fresh Hall sample permits an authorized restart");
    check(executor.disable(), "disable stops the restarted drive");
}

void test_runtime_faults_fail_closed()
{
    const auto sequence = mc::profiles::DB42S03HallProfile::observed_sequence;
    const auto table = synthetic_table();
    app::SixStepDrive drive(sequence);
    FakePwm output;
    FakeFaultInput fault_input;
    app::MotorRunExecutor executor(drive, output, fault_input);

    check(executor.configure_commutation(table), "fault fixture table configured");
    check(executor.set_pwm({20000U, 0.2F}), "fault fixture PWM configured");
    executor.sample_hall(sequence[0]);
    check(executor.arm_motor_run(valid_prerequisites()), "fault fixture armed");
    output.apply_succeeds = false;
    check(!executor.start(true, true, true), "failed output apply rejects start");
    check(drive.state() == app::DriveState::FaultLatched &&
              executor.output_command_state() ==
                  app::MotorOutputCommandState::Faulted &&
              !output.active,
          "failed output apply latches fault and requests output disable");
    check(!executor.arm_motor_run(valid_prerequisites()),
          "output failure blocks re-arm until acknowledged clear");
    check(executor.clear_fault(true, true), "output fault can be acknowledged");

    output.apply_succeeds = true;
    executor.sample_hall(sequence[0]);
    check(executor.arm_motor_run(valid_prerequisites()), "re-arm after clear");
    check(executor.start(true, true, true), "restart after acknowledged clear");
    fault_input.active = true;
    check(!executor.poll_hardware_fault(),
          "periodic hardware-fault poll reports an active trip");
    check(drive.state() == app::DriveState::FaultLatched &&
              executor.output_command_state() ==
                  app::MotorOutputCommandState::DisabledCommanded &&
              !output.active,
          "live hardware trip latches fault and disables output");
    check(!executor.clear_fault(true, true),
          "active hardware trip cannot be cleared");
    fault_input.active = false;
    check(executor.clear_fault(true, true),
          "hardware trip clears only after input is inactive and acknowledged");
}

void test_disable_failure_blocks_output()
{
    app::SixStepDrive drive(mc::profiles::DB42S03HallProfile::observed_sequence);
    FakePwm output;
    FakeFaultInput fault_input;
    output.disable_succeeds = false;
    app::MotorRunExecutor executor(drive, output, fault_input);

    check(executor.output_command_state() ==
                  app::MotorOutputCommandState::Faulted &&
              drive.state() == app::DriveState::FaultLatched,
          "failed disabled-state command latches a startup fault");
    check(!executor.configure_commutation(synthetic_table()),
          "faulted output interface cannot be configured for a run");
    check(output.apply_calls == 0U, "failed disable never falls through to apply");
}

void test_disable_failure_after_start_is_reported()
{
    const auto sequence = mc::profiles::DB42S03HallProfile::observed_sequence;
    app::SixStepDrive drive(sequence);
    FakePwm output;
    FakeFaultInput fault_input;
    app::MotorRunExecutor executor(drive, output, fault_input);

    check(executor.configure_commutation(synthetic_table()),
          "disable failure fixture table configured");
    check(executor.set_pwm({20000U, 0.2F}),
          "disable failure fixture PWM configured");
    executor.sample_hall(sequence[0]);
    check(executor.arm_motor_run(valid_prerequisites()),
          "disable failure fixture armed");
    check(executor.start(true, true, true), "disable failure fixture starts");

    output.disable_succeeds = false;
    check(!executor.stop(), "failed output disable is reported");
    check(executor.output_command_state() ==
                  app::MotorOutputCommandState::Faulted &&
              drive.state() == app::DriveState::FaultLatched,
          "failed output disable latches an output fault");
    check(!executor.start(true, true, true),
          "failed output disable blocks subsequent start");
}

void test_stale_feedback_fault_disables_and_latches()
{
    const auto sequence = mc::profiles::DB42S03HallProfile::observed_sequence;
    app::SixStepDrive drive(sequence);
    FakePwm output;
    FakeFaultInput fault_input;
    app::MotorRunExecutor executor(drive, output, fault_input);

    check(executor.configure_commutation(synthetic_table()),
          "stale-feedback fixture table configured");
    check(executor.set_pwm({20000U, 0.2F}),
          "stale-feedback fixture PWM configured");
    executor.sample_hall(sequence[0]);
    check(executor.arm_motor_run(valid_prerequisites()),
          "stale-feedback fixture armed");
    check(executor.start(true, true, true),
          "stale-feedback fixture starts");

    executor.report_fault(app::Fault::FeedbackStale);
    check(drive.has_fault() && drive.state() == app::DriveState::FaultLatched &&
              !output.active &&
              executor.output_command_state() ==
                  app::MotorOutputCommandState::DisabledCommanded,
          "reported stale feedback disables output and latches the drive fault");
    check(!executor.arm_motor_run(valid_prerequisites()),
          "latched feedback fault blocks re-arm");
    check(!executor.clear_fault(false, true),
          "fault cannot clear before hardware is reported normal");
    check(executor.clear_fault(true, true),
          "fault clears only after safe hardware and operator acknowledgement");
    check(!drive.motor_run_armed() && !output.active,
          "fault clear does not arm or restart the motor");
}

} // namespace

int main()
{
    test_hall_to_output_and_stop();
    test_runtime_faults_fail_closed();
    test_disable_failure_blocks_output();
    test_disable_failure_after_start_is_reported();
    test_stale_feedback_fault_disables_and_latches();
    std::cout << "PASS: motor-run output orchestration tests\n";
}
