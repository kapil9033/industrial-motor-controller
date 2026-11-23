#pragma once
#include <cstdint>

namespace platform {
// Hardware interfaces only. No implementation, MCU register write or output enable.
struct CurrentSample { float ia_a{0}; float ib_a{0}; float ic_a{0}; bool valid{false}; };
struct RotorSample { float electrical_angle_rad{0}; float velocity_rad_s{0}; bool valid{false}; };
class IPwm {
public:
    virtual ~IPwm() = default;
    virtual void force_disabled() = 0;
    // Deliberately no enable method: add only after a safety review.
};
class ICurrentSense { public: virtual ~ICurrentSense() = default; virtual CurrentSample sample() = 0; };
class IRotorSensor { public: virtual ~IRotorSensor() = default; virtual RotorSample sample() = 0; };
class IFaultInput { public: virtual ~IFaultInput() = default; virtual bool hardware_trip_active() const = 0; };
// TODO: Define timestamps, sensor validation, bounded sampling, watchdog, analog calibration.
// TODO: Implement target adapters only after motor driver pin/polarity protection review.
} // namespace platform
