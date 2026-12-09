#pragma once

#include "motor_control/six_step_commutation.hpp"

#include <cstdint>

namespace platform {
// Hardware interfaces only. No implementation, MCU register write or output enable.
struct CurrentSample { float ia_a{0}; float ib_a{0}; float ic_a{0}; bool valid{false}; };
struct RotorSample { float electrical_angle_rad{0}; float velocity_rad_s{0}; bool valid{false}; };
class IPwm {
public:
    // Non-owning interface; objects are never deleted through this base.
    // Return values acknowledge a logical command; they do not prove pin/gate state.
    virtual bool force_disabled() noexcept = 0;
    virtual bool apply(const mc::GatePattern& pattern,
                       mc::PwmSettings settings) noexcept = 0;
};
class ICurrentSense { public: virtual ~ICurrentSense() = default; virtual CurrentSample sample() = 0; };
class IRotorSensor { public: virtual ~IRotorSensor() = default; virtual RotorSample sample() = 0; };
class IFaultInput {
public:
    // Non-owning interface; objects are never deleted through this base.
    virtual bool hardware_trip_active() const noexcept = 0;
};
// TODO: Define timestamps, sensor validation, bounded sampling, watchdog, analog calibration.
// Implement target PWM adapters only after motor-driver mapping and protection review.
} // namespace platform
