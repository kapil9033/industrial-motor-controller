#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "motor_control/finite.hpp"
#include "motor_control/six_step_current_controller.hpp"

namespace app {

enum class MotorControlStage : std::uint8_t {
    ObserveOnly,
    HallBringUp,
    CurrentLoop,
    SpeedLoop
};

enum class CurrentSenseTopology : std::uint8_t {
    Unconfigured,
    ThreeShunt,
    SingleShunt
};

enum class TripPolarity : std::uint8_t {
    Unknown,
    ActiveLow,
    ActiveHigh
};

enum class GpioPort : std::uint8_t {
    Unassigned,
    A,
    B,
    C,
    D,
    E,
    F,
    G
};

struct AdcChannelAssignment final {
    std::uint8_t adc_instance{0U};
    std::uint8_t channel{0U};
    GpioPort gpio_port{GpioPort::Unassigned};
    std::uint8_t gpio_pin{0U};
    bool assigned{false};
    bool route_verified{false};

    bool complete() const noexcept
    {
        return assigned && route_verified && adc_instance > 0U &&
               gpio_port != GpioPort::Unassigned && gpio_pin <= 15U;
    }
};

struct CurrentChannelCalibration final {
    AdcChannelAssignment input{};
    float zero_current_code{0.0F};
    float shunt_resistance_ohm{0.0F};
    float amplifier_gain_v_per_v{0.0F};
    bool calibration_verified{false};

    bool complete(std::uint8_t adc_resolution_bits) const noexcept
    {
        return input.complete() &&
               mc::is_finite(zero_current_code) &&
               zero_current_code >= 0.0F &&
               zero_current_code <
                   static_cast<float>(std::uint32_t{1U} <<
                                      adc_resolution_bits) &&
               mc::is_finite(shunt_resistance_ohm) &&
               shunt_resistance_ohm > 0.0F &&
               mc::is_finite(amplifier_gain_v_per_v) &&
               amplifier_gain_v_per_v > 0.0F &&
               calibration_verified;
    }
};

struct CurrentSenseConfiguration final {
    CurrentSenseTopology topology{CurrentSenseTopology::Unconfigured};
    std::array<CurrentChannelCalibration, 3U> phase_channels{};
    std::uint8_t adc_resolution_bits{0U};
    float adc_reference_v{0.0F};
    std::uint32_t pwm_sample_period_us{0U};
    std::uint32_t sample_delay_ns{0U};
    std::uint16_t sample_window_cycles{0U};
    bool pwm_sample_trigger_verified{false};
    bool single_shunt_reconstruction_verified{false};

    bool complete() const noexcept
    {
        if (topology == CurrentSenseTopology::Unconfigured ||
            adc_resolution_bits == 0U || adc_resolution_bits > 16U ||
            !mc::is_finite(adc_reference_v) || adc_reference_v <= 0.0F ||
            pwm_sample_period_us == 0U || sample_delay_ns == 0U ||
            sample_window_cycles == 0U ||
            !pwm_sample_trigger_verified) {
            return false;
        }

        if (topology == CurrentSenseTopology::ThreeShunt) {
            for (std::size_t i = 0U; i < phase_channels.size(); ++i) {
                if (!phase_channels[i].complete(adc_resolution_bits)) {
                    return false;
                }
                for (std::size_t j = i + 1U; j < phase_channels.size(); ++j) {
                    if (phase_channels[i].input.adc_instance ==
                            phase_channels[j].input.adc_instance &&
                        phase_channels[i].input.channel ==
                            phase_channels[j].input.channel) {
                        return false;
                    }
                }
            }
            return true;
        }

        return phase_channels[0].complete(adc_resolution_bits) &&
               single_shunt_reconstruction_verified;
    }
};

struct OvercurrentTripConfiguration final {
    GpioPort gpio_port{GpioPort::Unassigned};
    std::uint8_t gpio_pin{0U};
    TripPolarity polarity{TripPolarity::Unknown};
    float trip_current_a{0.0F};
    bool route_verified{false};
    bool threshold_verified{false};
    bool break_response_verified{false};

    bool complete() const noexcept
    {
        return gpio_port != GpioPort::Unassigned && gpio_pin <= 15U &&
               route_verified && polarity != TripPolarity::Unknown &&
               mc::is_finite(trip_current_a) && trip_current_a > 0.0F &&
               threshold_verified && break_response_verified;
    }
};

struct IndependentInhibitConfiguration final {
    bool installed{false};
    bool default_safe_state_verified{false};
    bool fault_latch_verified{false};

    bool complete() const noexcept
    {
        return installed && default_safe_state_verified && fault_latch_verified;
    }
};

struct InitialBenchLimits final {
    // Software bounds only; they are not qualified operating setpoints.
    float max_bus_voltage_v{12.0F};
    float motor_absolute_voltage_v{24.0F};
    float supply_current_continuous_a{0.5F};
    float supply_current_transient_a{1.0F};
    std::uint32_t supply_transient_duration_ms{0U};
    float phase_current_continuous_a{0.0F};
    float phase_current_transient_a{0.0F};
    float max_duty_fraction{0.0F};
    float max_speed_rpm{0.0F};
    float max_acceleration_rpm_per_s{0.0F};
    std::uint32_t max_run_duration_ms{0U};

    bool complete() const noexcept
    {
        return mc::is_finite(max_bus_voltage_v) &&
               max_bus_voltage_v > 0.0F && max_bus_voltage_v <= 12.0F &&
               mc::is_finite(motor_absolute_voltage_v) &&
               motor_absolute_voltage_v > 0.0F &&
               motor_absolute_voltage_v <= 24.0F &&
               mc::is_finite(supply_current_continuous_a) &&
               supply_current_continuous_a > 0.0F &&
               supply_current_continuous_a <= 0.5F &&
               mc::is_finite(supply_current_transient_a) &&
               supply_current_transient_a >= supply_current_continuous_a &&
               supply_current_transient_a <= 1.0F &&
               supply_transient_duration_ms > 0U &&
               mc::is_finite(phase_current_continuous_a) &&
               phase_current_continuous_a > 0.0F &&
               mc::is_finite(phase_current_transient_a) &&
               phase_current_transient_a >= phase_current_continuous_a &&
               phase_current_transient_a <= 1.0F &&
               mc::is_finite(max_duty_fraction) &&
               max_duty_fraction > 0.0F && max_duty_fraction <= 0.2F &&
               mc::is_finite(max_speed_rpm) && max_speed_rpm > 0.0F &&
               max_speed_rpm <= 1000.0F &&
               mc::is_finite(max_acceleration_rpm_per_s) &&
               max_acceleration_rpm_per_s > 0.0F &&
               max_run_duration_ms > 0U;
    }
};

using CurrentLoopConfiguration = mc::SixStepCurrentControllerConfiguration;

struct SpeedLoopConfiguration final {
    float kp_amp_per_rad_per_second{0.0F};
    float ki_amp_per_rad_per_second_second{0.0F};
    float max_speed_rpm{0.0F};
    float max_acceleration_rpm_per_s{0.0F};
    std::uint32_t period_us{0U};
    bool gains_validated{false};

    bool complete(const InitialBenchLimits& limits) const noexcept
    {
        return mc::is_finite(kp_amp_per_rad_per_second) &&
               mc::is_finite(ki_amp_per_rad_per_second_second) &&
               kp_amp_per_rad_per_second >= 0.0F &&
               ki_amp_per_rad_per_second_second >= 0.0F &&
               mc::is_finite(max_speed_rpm) && max_speed_rpm > 0.0F &&
               max_speed_rpm <= limits.max_speed_rpm &&
               mc::is_finite(max_acceleration_rpm_per_s) &&
               max_acceleration_rpm_per_s > 0.0F &&
               max_acceleration_rpm_per_s <=
                   limits.max_acceleration_rpm_per_s &&
               period_us > 0U && gains_validated;
    }
};

struct MotorRunTimeouts final {
    std::uint32_t hall_feedback_timeout_us{0U};
    std::uint32_t current_feedback_timeout_us{0U};
    std::uint32_t uart_command_timeout_ms{0U};

    bool complete() const noexcept
    {
        return hall_feedback_timeout_us > 0U &&
               current_feedback_timeout_us > 0U &&
               uart_command_timeout_ms > 0U;
    }
};

struct StagedMotorRunConfiguration final {
    MotorControlStage stage{MotorControlStage::ObserveOnly};
    CurrentSenseConfiguration current_sense{};
    OvercurrentTripConfiguration overcurrent_trip{};
    IndependentInhibitConfiguration independent_inhibit{};
    InitialBenchLimits limits{};
    CurrentLoopConfiguration current_loop{};
    SpeedLoopConfiguration speed_loop{};
    MotorRunTimeouts timeouts{};
    bool commutation_table_qualified{false};
    bool hall_mapping_verified{false};
    bool bus_voltage_monitor_verified{false};
    bool timer_break_verified{false};
    bool mechanical_guard_verified{false};

    bool complete_for(MotorControlStage requested_stage) const noexcept
    {
        const auto valid_stage = [](MotorControlStage value) noexcept {
            return value == MotorControlStage::ObserveOnly ||
                   value == MotorControlStage::HallBringUp ||
                   value == MotorControlStage::CurrentLoop ||
                   value == MotorControlStage::SpeedLoop;
        };
        if (!valid_stage(stage) || !valid_stage(requested_stage) ||
            stage < requested_stage) {
            return false;
        }
        if (requested_stage == MotorControlStage::ObserveOnly) {
            return true;
        }
        if (!commutation_table_qualified || !hall_mapping_verified ||
            !bus_voltage_monitor_verified || !current_sense.complete() ||
            !overcurrent_trip.complete() || !independent_inhibit.complete() ||
            !timer_break_verified || !mechanical_guard_verified ||
            !limits.complete() || !timeouts.complete() ||
            overcurrent_trip.trip_current_a >
                limits.phase_current_transient_a) {
            return false;
        }
        if (requested_stage == MotorControlStage::CurrentLoop ||
            requested_stage == MotorControlStage::SpeedLoop) {
            if (!current_loop.complete(limits.phase_current_continuous_a,
                                       limits.max_duty_fraction)) {
                return false;
            }
        }
        if (requested_stage == MotorControlStage::SpeedLoop) {
            return speed_loop.complete(limits);
        }
        return requested_stage == MotorControlStage::HallBringUp ||
               requested_stage == MotorControlStage::CurrentLoop;
    }
};

} // namespace app
