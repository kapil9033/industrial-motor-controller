#include "application/six_step_drive.hpp"

namespace app {

SixStepDrive::SixStepDrive(mc::HallDecoder::Sequence hall_sequence) noexcept
    : hall_decoder_(hall_sequence), commutator_(hall_sequence)
{
}

bool SixStepDrive::configure_commutation(const mc::CommutationTable& table) noexcept
{
    stop();
    motor_run_gate_.disarm();
    return commutator_.configure(table);
}

bool SixStepDrive::set_pwm(mc::PwmSettings settings) noexcept
{
    stop();
    motor_run_gate_.disarm();
    return commutator_.set_pwm(settings);
}

bool SixStepDrive::start(bool authorized, bool hardware_ready, bool sensors_ready) noexcept
{
    // Every start request requires a new successful software authorization.
    if (!motor_run_gate_.armed()) {
        stop();
        return false;
    }
    stop();
    if (!commutator_.configured() ||
        !mc::SixStepCommutator::is_valid_pwm(commutator_.pwm_settings()) ||
        !hall_decoder_.snapshot().valid ||
        faults_.has_fault()) {
        if (!hall_decoder_.snapshot().valid) {
            latch_sensor_fault();
        }
        force_all_off();
        return false;
    }

    if (!state_machine_.request_ready(hardware_ready, sensors_ready) ||
        !state_machine_.request_active(authorized, hardware_ready, sensors_ready,
                                      faults_.has_fault())) {
        stop();
        return false;
    }

    commanded_pattern_ = commutator_.output_for(hall_decoder_.snapshot().state, direction_);
    commanded_duty_cycle_ = commutator_.pwm_settings().duty_cycle;
    return true;
}

void SixStepDrive::stop() noexcept
{
    force_all_off();
    state_machine_.disable();
}

void SixStepDrive::disable() noexcept
{
    motor_run_gate_.disarm();
    stop();
}

bool SixStepDrive::clear_fault(bool hardware_ready, bool operator_acknowledged) noexcept
{
    stop();
    motor_run_gate_.disarm();
    if (!faults_.clear_all(hardware_ready, operator_acknowledged)) {
        return false;
    }
    return state_machine_.clear_fault(hardware_ready, faults_.has_fault());
}

void SixStepDrive::set_direction(mc::CommutationDirection direction) noexcept
{
    if (direction != mc::CommutationDirection::Forward &&
        direction != mc::CommutationDirection::Reverse) {
        stop();
        motor_run_gate_.disarm();
        return;
    }
    direction_ = direction;
    if (state_machine_.state() == DriveState::Active) {
        commanded_pattern_ =
            commutator_.output_for(hall_decoder_.snapshot().state, direction_);
    }
}

void SixStepDrive::sample_hall(std::uint8_t raw_state) noexcept
{
    const mc::HallUpdate update = hall_decoder_.update(raw_state);
    if (update == mc::HallUpdate::InvalidState ||
        update == mc::HallUpdate::IllegalTransition) {
        latch_sensor_fault();
        return;
    }

    if (state_machine_.state() == DriveState::Active &&
        update != mc::HallUpdate::Unchanged) {
        commanded_pattern_ = commutator_.output_for(raw_state, direction_);
    }
}

DriveState SixStepDrive::state() const noexcept
{
    return state_machine_.state();
}

bool SixStepDrive::has_fault() const noexcept
{
    return faults_.has_fault();
}

std::uint32_t SixStepDrive::fault_mask() const noexcept
{
    return faults_.mask();
}

mc::GatePattern SixStepDrive::commanded_pattern() const noexcept
{
    return commanded_pattern_;
}

float SixStepDrive::commanded_duty_cycle() const noexcept
{
    return commanded_duty_cycle_;
}

mc::PwmSettings SixStepDrive::pwm_settings() const noexcept
{
    return commutator_.pwm_settings();
}

bool SixStepDrive::arm_motor_run(const MotorRunPrerequisites& prerequisites) noexcept
{
    return motor_run_gate_.arm(prerequisites);
}

void SixStepDrive::disarm_motor_run() noexcept
{
    motor_run_gate_.disarm();
    stop();
}

bool SixStepDrive::motor_run_armed() const noexcept
{
    return motor_run_gate_.armed();
}

void SixStepDrive::latch_hardware_trip() noexcept
{
    latch_fault(Fault::HardwareTrip);
}

void SixStepDrive::latch_fault(Fault fault) noexcept
{
    if (fault == Fault::None) {
        return;
    }
    faults_.report(fault);
    state_machine_.trip();
    motor_run_gate_.disarm();
    force_all_off();
}

void SixStepDrive::latch_output_failure() noexcept
{
    latch_fault(Fault::OutputFailure);
}

void SixStepDrive::latch_sensor_fault() noexcept
{
    latch_fault(Fault::SensorInvalid);
}

void SixStepDrive::force_all_off() noexcept
{
    commanded_pattern_ = commutator_.all_off();
    commanded_duty_cycle_ = 0.0F;
}

} // namespace app
