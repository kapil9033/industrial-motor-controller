#pragma once

#include "application/drive_state.hpp"
#include "application/fault_manager.hpp"
#include "application/motor_run_gate.hpp"
#include "motor_control/hall_decoder.hpp"
#include "motor_control/six_step_commutation.hpp"

namespace app {

class SixStepDrive final {
public:
    explicit SixStepDrive(mc::HallDecoder::Sequence hall_sequence) noexcept;

    bool configure_commutation(const mc::CommutationTable& table) noexcept;
    bool set_pwm(mc::PwmSettings settings) noexcept;
    bool start(bool authorized, bool hardware_ready, bool sensors_ready) noexcept;
    void stop() noexcept;
    void disable() noexcept;
    bool clear_fault(bool hardware_ready, bool operator_acknowledged) noexcept;
    void set_direction(mc::CommutationDirection direction) noexcept;
    void sample_hall(std::uint8_t raw_state) noexcept;
    bool arm_motor_run(const MotorRunPrerequisites& prerequisites) noexcept;
    void disarm_motor_run() noexcept;
    bool motor_run_armed() const noexcept;
    void latch_fault(Fault fault) noexcept;
    void latch_hardware_trip() noexcept;
    void latch_output_failure() noexcept;

    DriveState state() const noexcept;
    bool has_fault() const noexcept;
    // Latched Fault bits (SensorInvalid=4, HardwareTrip=16, OutputFailure=32, FeedbackStale=64).
    std::uint32_t fault_mask() const noexcept;
    mc::GatePattern commanded_pattern() const noexcept;
    float commanded_duty_cycle() const noexcept;
    mc::PwmSettings pwm_settings() const noexcept;

private:
    void latch_sensor_fault() noexcept;
    void force_all_off() noexcept;

    DriveStateMachine state_machine_{};
    FaultManager faults_{};
    mc::HallDecoder hall_decoder_;
    mc::SixStepCommutator commutator_;
    mc::CommutationDirection direction_{mc::CommutationDirection::Forward};
    MotorRunGate motor_run_gate_{};
    mc::GatePattern commanded_pattern_{mc::GatePattern::all_off()};
    float commanded_duty_cycle_{0.0F};
};

} // namespace app
