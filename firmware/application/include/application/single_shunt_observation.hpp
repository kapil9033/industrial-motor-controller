#pragma once
#include "application/feedback_loop.hpp"

namespace app {
// A single-shunt sample is a scalar observation, never three phase currents.
// Calibration and sampling-window evidence must come from the installed board.
struct SingleShuntObservationProfile {
    CurrentChannelCalibration channel{};
    std::uint8_t raw_rank{0}; // zero-based rank in the diagnostic ADC sequence
    std::uint8_t adc_resolution_bits{0};
    float adc_reference_v{0};
    bool rank_route_verified{false};
    bool sample_window_verified{false};

    bool complete() const noexcept {
        return raw_rank < 3 && adc_resolution_bits > 0 &&
            adc_resolution_bits <= 16 && rank_route_verified &&
            sample_window_verified && mc::is_finite(adc_reference_v) &&
            adc_reference_v > 0 && channel.complete(adc_resolution_bits);
    }
};
enum class SingleShuntObservationStatus : std::uint8_t {
    Unconfigured, InvalidRaw, Unsynchronized, InvalidTime, Saturated,
    InvalidCalibration, Valid
};
struct SingleShuntObservation {
    SingleShuntObservationStatus status{SingleShuntObservationStatus::Unconfigured};
    float shunt_current_a{0};
    static constexpr bool physical_output_authorized = false;
};
// Calculation only. No reconstruction, actuator interface or protection claim.
inline SingleShuntObservation observe_single_shunt(
    const SingleShuntObservationProfile& profile, const RawCurrentFrame& raw,
    std::uint64_t now_us, std::uint64_t max_age_us) noexcept {
    using S = SingleShuntObservationStatus;
    if (!profile.complete()) return {};
    if (!raw.valid) return {S::InvalidRaw, 0};
    if (!raw.pwm_synchronized) return {S::Unsynchronized, 0};
    if (max_age_us == 0 || raw.timestamp_us > now_us ||
        now_us - raw.timestamp_us >= max_age_us) return {S::InvalidTime, 0};
    const auto full = (std::uint32_t{1} << profile.adc_resolution_bits) - 1U;
    const auto code = raw.code[profile.raw_rank];
    if (code == 0 || code >= full) return {S::Saturated, 0};
    const auto& c = profile.channel;
    const float scale = c.shunt_resistance_ohm * c.amplifier_gain_v_per_v;
    if (!mc::is_finite(scale) || scale <= 0) return {S::InvalidCalibration, 0};
    const float current = (static_cast<float>(code) - c.zero_current_code)
        * profile.adc_reference_v / static_cast<float>(full) / scale;
    if (!mc::is_finite(current)) return {S::InvalidCalibration, 0};
    return {S::Valid, current};
}
} // namespace app
