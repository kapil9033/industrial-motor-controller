#include "application/execution_request_adapter.hpp"
#include <cmath>

namespace app {
namespace {

RequestDecision reject(RequestReason reason) noexcept
{
    return {RequestIntent::Disable, reason, motor_execution_request_init()};
}

bool phase_role(const mc::PhaseInputs& phase, motor_phase_role_t& role) noexcept
{
    if (phase.hin && !phase.lin) {
        role = MOTOR_PHASE_SOURCE;
    } else if (!phase.hin && !phase.lin) {
        role = MOTOR_PHASE_SINK;
    } else if (!phase.hin && phase.lin) {
        role = MOTOR_PHASE_FLOAT;
    } else {
        return false;
    }
    return true;
}

} // namespace

DriveCommandSnapshot snapshot_command(const SixStepDrive& drive) noexcept
{
    return {drive.state(), drive.has_fault(), drive.commanded_pattern(),
            drive.commanded_duty_cycle()};
}

RequestDecision make_execution_request(const DriveCommandSnapshot& snapshot,
                                      std::uint8_t motor_id,
                                      bool simulation_authorized) noexcept
{
    if (motor_id == 0U) return reject(RequestReason::InvalidMotor);
    if (snapshot.fault || snapshot.state == DriveState::FaultLatched)
        return reject(RequestReason::Fault);
    switch (snapshot.state) {
    case DriveState::Disabled:
    case DriveState::Ready:
        return reject(RequestReason::NotActive);
    case DriveState::Active:
        break;
    default:
        return reject(RequestReason::InvalidState);
    }
    if (!simulation_authorized) return reject(RequestReason::Unauthorized);
    if (!std::isfinite(snapshot.duty) || snapshot.duty < 0.0F || snapshot.duty > 1.0F)
        return reject(RequestReason::InvalidDuty);
    if (snapshot.pattern == mc::GatePattern::all_off())
        return reject(RequestReason::AllOff);

    motor_phase_role_t u{}, v{}, w{};
    if (!phase_role(snapshot.pattern.u, u) || !phase_role(snapshot.pattern.v, v) ||
        !phase_role(snapshot.pattern.w, w))
        return reject(RequestReason::InvalidPattern);

    // Nearest permille, halfway rounded upward for nonnegative duty.
    // Validate before conversion; zero remains an execution duty, not disable.
    const auto duty = static_cast<std::int16_t>(
        std::floor(static_cast<double>(snapshot.duty) * 1000.0 + 0.5));
    const auto request = motor_execution_request_create(motor_id, u, v, w, duty);
    if (!motor_execution_request_validate(&request))
        return reject(RequestReason::InvalidPattern);
    return {RequestIntent::Execute, RequestReason::Accepted, request};
}

} // namespace app
