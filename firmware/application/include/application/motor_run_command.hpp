#pragma once

#include <cstdint>

namespace app {

enum class MotorRunCommandType : std::uint8_t {
    Start,
    Stop,
    SetSpeedRpm,
    ClearFault
};

struct MotorRunCommand final {
    MotorRunCommandType type{MotorRunCommandType::Stop};
    std::uint32_t speed_rpm{0U};
};

class MotorRunRequestState final {
public:
    bool apply(const MotorRunCommand& command,
               std::uint32_t max_speed_rpm) noexcept;
    void latch_fault() noexcept;
    bool acknowledge_fault(bool hardware_conditions_normal,
                           bool operator_acknowledged) noexcept;

    bool start_requested() const noexcept { return start_requested_; }
    bool fault_latched() const noexcept { return fault_latched_; }
    std::uint32_t speed_setpoint_rpm() const noexcept
    {
        return speed_setpoint_rpm_;
    }

private:
    bool start_requested_{false};
    bool fault_latched_{false};
    std::uint32_t speed_setpoint_rpm_{0U};
};

} // namespace app
