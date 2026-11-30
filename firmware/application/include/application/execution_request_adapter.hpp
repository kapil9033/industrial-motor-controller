#pragma once

#include "application/six_step_drive.hpp"
#include "motor_execution_request.h"

namespace app {

// Host-only value snapshot. Caller serializes access to the drive.
// These are logical commands, not measured hardware states.
struct DriveCommandSnapshot {
    DriveState state{DriveState::Disabled};
    bool fault{false};
    mc::GatePattern pattern{};
    float duty{0.0F};
};

enum class RequestIntent { Disable, Execute };
enum class RequestReason {
    Accepted, NotActive, Fault, Unauthorized, InvalidMotor,
    InvalidState, AllOff, InvalidPattern, InvalidDuty
};

struct RequestDecision {
    RequestIntent intent{RequestIntent::Disable};
    RequestReason reason{RequestReason::NotActive};
    motor_execution_request_t request{};
};

DriveCommandSnapshot snapshot_command(const SixStepDrive& drive) noexcept;

// Pure conversion: no backend dispatch, no hardware authorization.
// Disable decisions always carry the canonical invalid C request.
RequestDecision make_execution_request(const DriveCommandSnapshot& snapshot,
                                      std::uint8_t motor_id,
                                      bool simulation_authorized) noexcept;

} // namespace app
