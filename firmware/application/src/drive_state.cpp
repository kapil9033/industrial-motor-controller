#include "application/drive_state.hpp"
namespace app {
bool DriveStateMachine::request_ready(bool hardware_ok, bool sensors_ok) noexcept {
    if ((state_ != DriveState::Disabled && state_ != DriveState::Ready) ||
        !hardware_ok || !sensors_ok) return false;
    state_ = DriveState::Ready;
    return true;
}
bool DriveStateMachine::request_active(bool authorized, bool hardware_ok,
                                       bool sensors_ok, bool fault_present) noexcept {
    if (fault_present) trip();
    if (state_ != DriveState::Ready || !authorized || !hardware_ok || !sensors_ok) {
        return false;
    }
    state_ = DriveState::Active;
    return true;
}
bool DriveStateMachine::clear_fault(bool hardware_ok, bool fault_present) noexcept {
    if (state_ != DriveState::FaultLatched || !hardware_ok || fault_present) return false;
    state_ = DriveState::Disabled;
    return true;
}
}
