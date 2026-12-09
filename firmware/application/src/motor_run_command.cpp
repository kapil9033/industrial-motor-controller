#include "application/motor_run_command.hpp"

namespace app {

bool MotorRunRequestState::apply(
    const MotorRunCommand& command, std::uint32_t max_speed_rpm) noexcept
{
    switch (command.type) {
    case MotorRunCommandType::Stop:
        start_requested_ = false;
        speed_setpoint_rpm_ = 0U;
        return true;
    case MotorRunCommandType::SetSpeedRpm:
        if (fault_latched_ || max_speed_rpm == 0U ||
            command.speed_rpm == 0U ||
            command.speed_rpm > max_speed_rpm) {
            return false;
        }
        speed_setpoint_rpm_ = command.speed_rpm;
        return true;
    case MotorRunCommandType::Start:
        if (fault_latched_ || max_speed_rpm == 0U ||
            speed_setpoint_rpm_ == 0U ||
            speed_setpoint_rpm_ > max_speed_rpm) {
            return false;
        }
        start_requested_ = true;
        return true;
    case MotorRunCommandType::ClearFault:
        return false;
    }
    return false;
}

void MotorRunRequestState::latch_fault() noexcept
{
    start_requested_ = false;
    speed_setpoint_rpm_ = 0U;
    fault_latched_ = true;
}

bool MotorRunRequestState::acknowledge_fault(
    bool hardware_conditions_normal, bool operator_acknowledged) noexcept
{
    if (!fault_latched_ || !hardware_conditions_normal ||
        !operator_acknowledged) {
        return false;
    }
    fault_latched_ = false;
    start_requested_ = false;
    speed_setpoint_rpm_ = 0U;
    return true;
}

} // namespace app
