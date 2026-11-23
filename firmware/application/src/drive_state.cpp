#include "application/drive_state.hpp"
namespace app {
bool DriveStateMachine::request_ready(bool hardware_ok, bool sensors_ok) noexcept {
    if (state_ == DriveState::Fault || !hardware_ok || !sensors_ok) return false;
    state_ = DriveState::Ready;
    return true;
}
bool DriveStateMachine::clear_fault(bool hardware_ok) noexcept {
    if (state_ != DriveState::Fault || !hardware_ok) return false;
    state_ = DriveState::Disabled;
    return true;
}
// TODO: Motor enable is deliberately absent. `Ready` never authorizes PWM.
}
