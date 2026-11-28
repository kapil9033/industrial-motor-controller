#pragma once
namespace app {
enum class DriveState { Disabled, Ready, FaultLatched, Fault = FaultLatched, Active };
class DriveStateMachine {
public:
    DriveState state() const noexcept { return state_; }
    bool request_ready(bool hardware_ok, bool sensors_ok) noexcept;
    // Active is a host model state. This class owns no hardware outputs.
    bool request_active(bool authorized, bool hardware_ok, bool sensors_ok,
                        bool fault_present) noexcept;
    void disable() noexcept { if (state_ != DriveState::FaultLatched) state_ = DriveState::Disabled; }
    void trip() noexcept { state_ = DriveState::FaultLatched; }
    bool clear_fault(bool hardware_ok, bool fault_present = false) noexcept;
private:
    DriveState state_{DriveState::Disabled};
};
// TODO: This is NOT CiA 402 or a safety-certified drive state machine.
// Call trip() when a fault is observed outside an activation request.
}
