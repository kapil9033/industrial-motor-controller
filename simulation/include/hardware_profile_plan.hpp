#pragma once
#include "motor_control/profiles/motor_profile.hpp"
#include <array>
namespace app::planning {
using mc::profiles::MotorProfile;
using mc::profiles::Provenance;
struct BoardProfile {
    std::string_view model{}, revision{};
    Provenance provenance{Provenance::Unknown};
    unsigned logical_channels{};
    bool hall_interface{}, encoder_interface{};
};
struct InverterProfile {
    std::string_view model{}, revision{};
    Provenance provenance{Provenance::Unknown};
    std::optional<float> bus_min_v{}, bus_max_v{}, rated_current_a{};
};
BoardProfile nucleo_inventory() noexcept;
InverterProfile ihm08_inventory() noexcept;
enum class Compatibility { Invalid, Incomplete, Incompatible, NominalMatchOnly };
// Static nameplate screening only; not a current-limit or bus-voltage prescription.
Compatibility screen(const MotorProfile&,const BoardProfile&,const InverterProfile&) noexcept;

struct AxisPlan {
    unsigned motor{}, controller{}, channel{};
    MotorProfile motor_profile{};
    BoardProfile board{};
    InverterProfile inverter{};
};
struct Plan {
    std::array<AxisPlan,8> axes{};
    std::size_t count{};
};
enum class PlanResult { InvalidCount, InvalidIdentity, DuplicateMotor, DuplicateChannel,
                        ConflictingBoard, InvalidProfile, Incomplete, Incompatible, NominalMatchOnly };
PlanResult validate_plan(const Plan&) noexcept;
}
