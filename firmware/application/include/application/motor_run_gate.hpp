#pragma once

namespace app {

struct MotorRunPrerequisites {
    // Caller assertions; these flags are not measurements or hardware interlocks.
    bool commutation_table_qualified{false};
    bool hall_mapping_verified{false};
    bool independent_gate_inhibit_verified{false};
    bool timer_break_verified{false};
    bool adc_calibrated{false};
    bool overcurrent_verified{false};
    bool bus_voltage_verified{false};
    bool mechanical_guard_verified{false};
    bool operator_authorized{false};
};

class MotorRunGate final {
public:
    MotorRunGate() noexcept = default;

    bool arm(const MotorRunPrerequisites& prerequisites) noexcept;
    void disarm() noexcept;
    bool armed() const noexcept;

private:
    bool armed_{false};
};

} // namespace app
