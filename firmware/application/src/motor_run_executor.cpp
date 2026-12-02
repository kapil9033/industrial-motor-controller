#include "application/motor_run_executor.hpp"

namespace app {

MotorRunExecutor::MotorRunExecutor(SixStepDrive& drive, platform::IPwm& output,
                                   platform::IFaultInput& fault_input) noexcept
    : drive_(drive), output_(output), fault_input_(fault_input)
{
    (void)force_output_disabled();
}

bool MotorRunExecutor::configure_commutation(const mc::CommutationTable& table) noexcept
{
    if (!poll_hardware_fault()) {
        return false;
    }
    if (output_command_state_ == MotorOutputCommandState::Faulted) {
        (void)force_output_disabled();
        return false;
    }
    if (!force_output_disabled()) {
        return false;
    }
    hall_sample_since_stop_ = false;
    return drive_.configure_commutation(table);
}

bool MotorRunExecutor::set_pwm(mc::PwmSettings settings) noexcept
{
    if (!poll_hardware_fault()) {
        return false;
    }
    if (output_command_state_ == MotorOutputCommandState::Faulted) {
        (void)force_output_disabled();
        return false;
    }
    if (!force_output_disabled()) {
        return false;
    }
    hall_sample_since_stop_ = false;
    return drive_.set_pwm(settings);
}

bool MotorRunExecutor::arm_motor_run(
    const MotorRunPrerequisites& prerequisites) noexcept
{
    if (!poll_hardware_fault()) {
        return false;
    }
    if (output_command_state_ == MotorOutputCommandState::Faulted) {
        (void)force_output_disabled();
        return false;
    }
    if (drive_.has_fault()) {
        return false;
    }
    return drive_.arm_motor_run(prerequisites);
}

bool MotorRunExecutor::start(bool authorized, bool hardware_ready,
                             bool sensors_ready) noexcept
{
    if (!poll_hardware_fault()) {
        return false;
    }
    if (output_command_state_ == MotorOutputCommandState::Faulted) {
        (void)force_output_disabled();
        return false;
    }
    if (!hall_sample_since_stop_) {
        (void)force_output_disabled();
        return false;
    }
    if (!drive_.start(authorized, hardware_ready, sensors_ready)) {
        (void)force_output_disabled();
        return false;
    }
    return synchronize_output();
}

bool MotorRunExecutor::poll_hardware_fault() noexcept
{
    if (!fault_input_.hardware_trip_active()) {
        return true;
    }
    latch_hardware_trip();
    return false;
}

void MotorRunExecutor::sample_hall(std::uint8_t raw_state) noexcept
{
    if (!poll_hardware_fault()) {
        return;
    }
    drive_.sample_hall(raw_state);
    hall_sample_since_stop_ = !drive_.has_fault();
    if (drive_.state() != DriveState::Active || drive_.has_fault()) {
        (void)force_output_disabled();
        return;
    }
    (void)synchronize_output();
}

void MotorRunExecutor::set_direction(mc::CommutationDirection direction) noexcept
{
    if (!poll_hardware_fault()) {
        return;
    }
    drive_.set_direction(direction);
    if (drive_.state() != DriveState::Active || drive_.has_fault()) {
        (void)force_output_disabled();
        return;
    }
    (void)synchronize_output();
}

bool MotorRunExecutor::stop() noexcept
{
    drive_.stop();
    hall_sample_since_stop_ = false;
    return force_output_disabled();
}

bool MotorRunExecutor::disable() noexcept
{
    drive_.disable();
    hall_sample_since_stop_ = false;
    return force_output_disabled();
}

bool MotorRunExecutor::clear_fault(bool hardware_ready,
                                   bool operator_acknowledged) noexcept
{
    if (!poll_hardware_fault()) {
        return false;
    }
    if (!force_output_disabled()) {
        return false;
    }
    if (!drive_.clear_fault(hardware_ready, operator_acknowledged)) {
        return false;
    }
    hall_sample_since_stop_ = false;
    output_command_state_ = MotorOutputCommandState::DisabledCommanded;
    last_pattern_ = mc::GatePattern::all_off();
    last_pwm_ = {};
    return true;
}

MotorOutputCommandState MotorRunExecutor::output_command_state() const noexcept
{
    return output_command_state_;
}

bool MotorRunExecutor::synchronize_output() noexcept
{
    if (output_command_state_ == MotorOutputCommandState::Faulted) {
        (void)force_output_disabled();
        return false;
    }
    if (!poll_hardware_fault()) {
        return false;
    }
    if (drive_.state() != DriveState::Active || drive_.has_fault()) {
        return force_output_disabled();
    }

    const mc::GatePattern pattern = drive_.commanded_pattern();
    const mc::PwmSettings settings = drive_.pwm_settings();
    if (output_command_state_ == MotorOutputCommandState::ActiveCommanded &&
        pattern == last_pattern_ &&
        settings.frequency_hz == last_pwm_.frequency_hz &&
        settings.duty_cycle == last_pwm_.duty_cycle) {
        return true;
    }

    if (!output_.apply(pattern, settings)) {
        latch_output_failure();
        return false;
    }
    output_command_state_ = MotorOutputCommandState::ActiveCommanded;
    last_pattern_ = pattern;
    last_pwm_ = settings;
    return true;
}

bool MotorRunExecutor::force_output_disabled() noexcept
{
    if (!output_.force_disabled()) {
        output_command_state_ = MotorOutputCommandState::Faulted;
        drive_.latch_output_failure();
        return false;
    }
    if (output_command_state_ != MotorOutputCommandState::Faulted) {
        output_command_state_ = MotorOutputCommandState::DisabledCommanded;
    }
    last_pattern_ = mc::GatePattern::all_off();
    last_pwm_ = {};
    return true;
}

void MotorRunExecutor::latch_hardware_trip() noexcept
{
    drive_.latch_hardware_trip();
    hall_sample_since_stop_ = false;
    (void)force_output_disabled();
}

void MotorRunExecutor::latch_output_failure() noexcept
{
    output_command_state_ = MotorOutputCommandState::Faulted;
    hall_sample_since_stop_ = false;
    drive_.latch_output_failure();
    (void)output_.force_disabled();
}

} // namespace app
