#pragma once
namespace app {
enum class DriveState { Disabled, Ready, Fault };
class DriveStateMachine {
public:
    DriveState state() const noexcept { return state_; }
    bool request_ready(bool hardware_ok, bool sensors_ok) noexcept;
    void disable() noexcept { if (state_ != DriveState::Fault) state_ = DriveState::Disabled; }
    void trip() noexcept { state_ = DriveState::Fault; }
    bool clear_fault(bool hardware_ok) noexcept;
private:
    DriveState state_{DriveState::Disabled};
};
// TODO: This is NOT CiA 402 or a safety-certified drive state machine.
// TODO: Add complete enable guards, monitoring, e-stop handling and transitions.
}
