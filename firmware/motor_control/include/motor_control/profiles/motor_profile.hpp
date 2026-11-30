#pragma once
#include "motor_control/hall_decoder.hpp"
#include <optional>
#include <string_view>

namespace mc::profiles {
enum class Feedback { Hall, Encoder };
enum class Provenance { Synthetic, Reported, Unknown };
struct MotorProfile {
    std::string_view model{};
    Feedback feedback{Feedback::Hall};
    Provenance provenance{Provenance::Unknown};
    std::optional<float> nominal_voltage_v{}, rated_current_a{}, rated_speed_rpm{};
    std::optional<HallDecoder::Sequence> hall_sequence{};
    std::optional<unsigned> encoder_counts_per_rev{};
    std::optional<unsigned> pole_pairs{};
};
enum class MotorProfileResult { Complete, Incomplete, Invalid };
MotorProfileResult validate_motor(const MotorProfile& p) noexcept;
// Inventory values, not commissioning limits or authorization.
MotorProfile db42s03_inventory() noexcept;
MotorProfile encoder_inventory() noexcept;
}
