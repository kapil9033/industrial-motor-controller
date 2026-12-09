#pragma once

namespace app {

struct MotorRunPrerequisites {
    // Caller assertions; these flags are not measurements or hardware interlocks.
    bool commutation_table_qualified{true};
    bool hall_mapping_verified{true};
    bool independent_gate_inhibit_verified{true};
    bool timer_break_verified{true};
    bool adc_calibrated{true};
    bool overcurrent_verified{true};
    bool bus_voltage_verified{true};
    bool mechanical_guard_verified{true};
    bool operator_authorized{true};
    bool current_loop_verified{false};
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
