#pragma once

#include "application/six_step_drive.hpp"
#include "platform_interfaces.hpp"

namespace app {

// Reports the last accepted command, not measured electrical pin/gate state.
enum class MotorOutputCommandState {
    DisabledCommanded,
    ActiveCommanded,
    Faulted
};

class MotorRunExecutor final {
public:
    MotorRunExecutor(SixStepDrive& drive, platform::IPwm& output,
                     platform::IFaultInput& fault_input) noexcept;

    bool configure_commutation(const mc::CommutationTable& table) noexcept;
    bool set_pwm(mc::PwmSettings settings) noexcept;
    bool arm_motor_run(const MotorRunPrerequisites& prerequisites) noexcept;
    bool start(bool authorized, bool hardware_ready, bool sensors_ready) noexcept;
    bool poll_hardware_fault() noexcept;
    void report_fault(Fault fault) noexcept;
    void sample_hall(std::uint8_t raw_state) noexcept;
    void set_direction(mc::CommutationDirection direction) noexcept;
    bool stop() noexcept;
    bool disable() noexcept;
    bool clear_fault(bool hardware_ready, bool operator_acknowledged) noexcept;

    MotorOutputCommandState output_command_state() const noexcept;

private:
    bool synchronize_output() noexcept;
    bool force_output_disabled() noexcept;
    void latch_hardware_trip() noexcept;
    void latch_output_failure() noexcept;

    SixStepDrive& drive_;
    platform::IPwm& output_;
    platform::IFaultInput& fault_input_;
    MotorOutputCommandState output_command_state_{
        MotorOutputCommandState::DisabledCommanded};
    mc::GatePattern last_pattern_{mc::GatePattern::all_off()};
    mc::PwmSettings last_pwm_{};
    bool hall_sample_since_stop_{false};
};

} // namespace app
