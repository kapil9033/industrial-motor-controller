#include "application/motor_run_executor.hpp"

namespace app {

// Keep references to the drive, PWM output, and fault input, then request a
// safe disabled output before the executor can issue any active command.
MotorRunExecutor::MotorRunExecutor(SixStepDrive& drive, platform::IPwm& output,
                                   platform::IFaultInput& fault_input) noexcept
    : drive_(drive), output_(output), fault_input_(fault_input)
{
    (void)force_output_disabled();
}

// Configure the Hall-to-phase commutation table while output is disabled.
// Returns false if a hardware/output fault is present or the table is invalid.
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

// Set the PWM frequency and duty settings while output is disabled; the drive
// validates the settings, which are applied later when the drive becomes active.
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

// Arm the software motor-run gate only when hardware and drive fault checks
// pass and the supplied run prerequisites are accepted by the drive.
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

// Start only after a fresh Hall sample, successful authorization/readiness
// checks, and a fault-free drive; then send the active pattern to the PWM output.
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

// Check the physical fault input. An asserted trip is latched into the drive
// and causes the PWM output to be commanded off.
bool MotorRunExecutor::poll_hardware_fault() noexcept
{
    if (!fault_input_.hardware_trip_active()) {
        return true;
    }
    latch_hardware_trip();
    return false;
}

// Latch a reported software or hardware fault in the drive and command the
// output off. Fault::None is deliberately ignored.
void MotorRunExecutor::report_fault(Fault fault) noexcept
{
    if (fault == Fault::None) {
        return;
    }
    drive_.latch_fault(fault);
    hall_sample_since_stop_ = false;
    (void)force_output_disabled();
}

// Pass each raw Hall state to the drive. A valid sample is required before
// start; while active, changed Hall states update the commutation output.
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

// Change commutation direction. If the drive is active, immediately
// synchronize the resulting phase pattern; otherwise keep output disabled.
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

// Stop active commutation and command PWM off, but leave the motor-run gate
// armed so a later start can be requested after another valid Hall sample.
bool MotorRunExecutor::stop() noexcept
{
    drive_.stop();
    hall_sample_since_stop_ = false;
    return force_output_disabled();
}

// Disarm the motor-run gate, stop the drive, and command PWM off.
bool MotorRunExecutor::disable() noexcept
{
    drive_.disable();
    hall_sample_since_stop_ = false;
    return force_output_disabled();
}

// Clear latched drive faults only after the hardware input is clear, PWM is
// disabled, and the drive accepts the readiness and operator acknowledgement.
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

// Report the executor's last commanded output state; this is not electrical
// feedback proving the actual pin or gate-driver state.
MotorOutputCommandState MotorRunExecutor::output_command_state() const noexcept
{
    return output_command_state_;
}

// Send the drive's current phase pattern and PWM settings when active. Avoid
// duplicate commands; latch an output fault if the hardware adapter rejects one.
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

// Command the PWM adapter to turn output off and clear cached active settings.
// If disabling fails, latch an output failure; a prior Faulted state is retained.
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

// Convert a detected hardware trip into a latched drive fault and disabled
// output command.
void MotorRunExecutor::latch_hardware_trip() noexcept
{
    report_fault(Fault::HardwareTrip);
}

// Latch a PWM command failure in the drive and make a best-effort request to
// disable the output.
void MotorRunExecutor::latch_output_failure() noexcept
{
    output_command_state_ = MotorOutputCommandState::Faulted;
    hall_sample_since_stop_ = false;
    drive_.latch_fault(Fault::OutputFailure);
    (void)output_.force_disabled();
}

} // namespace app
