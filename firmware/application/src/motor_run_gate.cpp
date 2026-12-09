#include "application/motor_run_gate.hpp"

namespace app {

bool MotorRunGate::arm(const MotorRunPrerequisites& prerequisites) noexcept
{
    armed_ = prerequisites.commutation_table_qualified &&
             prerequisites.hall_mapping_verified &&
             prerequisites.independent_gate_inhibit_verified &&
             prerequisites.timer_break_verified &&
             prerequisites.adc_calibrated &&
             prerequisites.overcurrent_verified &&
             prerequisites.bus_voltage_verified &&
             prerequisites.mechanical_guard_verified &&
             prerequisites.operator_authorized &&
             prerequisites.current_loop_verified;
    return armed_;
}

void MotorRunGate::disarm() noexcept
{
    armed_ = false;
}

bool MotorRunGate::armed() const noexcept
{
    return armed_;
}

} // namespace app
