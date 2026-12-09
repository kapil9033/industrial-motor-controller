#pragma once
#include <cstdint>
namespace app {
enum class Fault : std::uint32_t {
    None = 0,
    OverCurrent = 1,
    OverVoltage = 2,
    SensorInvalid = 4,
    CommTimeout = 8,
    HardwareTrip = 16,
    OutputFailure = 32,
    FeedbackStale = 64
};
class FaultManager {
public:
    void report(Fault fault) noexcept;
    bool has_fault() const noexcept { return mask_ != 0u; }
    std::uint32_t mask() const noexcept { return mask_; }
    bool clear_all(bool hardware_conditions_normal, bool operator_acknowledged) noexcept;
private:
    std::uint32_t mask_{0u};
};
// TODO: Add fault priorities, permanent event storage and hardware trip line.
}
