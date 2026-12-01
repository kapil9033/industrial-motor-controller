#pragma once
#include <cstdint>

namespace app::bench {

// Select tuning/observation mode only. Never grants hardware authorization.
inline constexpr bool BENCH_TEST_MODE = true;

struct Config {
    // Default unconfigured: no duty demand until limits are supplied.
    // Duty in permille, current in mA, ramp in permille per update.
    std::uint16_t max_duty_permille{0};
    std::uint32_t current_limit_ma{0};
    std::uint16_t ramp_per_update{0};
    std::uint32_t max_sample_age_ticks{0};
};

enum class Fault : std::uint8_t {
    None, InvalidConfig, HardwareTrip, ThermalTrip, InvalidFeedback,
    Overcurrent, StaleFeedback, ClockRegression
};

struct Feedback {
    bool valid{false};
    bool hardware_trip{false};
    bool thermal_trip{false};
    std::uint32_t absolute_current_ma{0};
    std::uint64_t sample_tick{0};
};

struct Status {
    Fault fault{Fault::None};
    std::uint16_t requested_permille{0};
    std::uint16_t planned_permille{0};
    bool mode_enabled{BENCH_TEST_MODE};
    static constexpr bool physical_output_authorized=false;
};

// Portable demand planner. Deliberately has no gate pattern or PWM backend.
class Controller final {
public:
    explicit Controller(Config config) noexcept;
    Status update(std::uint16_t demand, Feedback feedback,
                  std::uint64_t now_tick) noexcept;
    void stop() noexcept;
    Status status() const noexcept { return status_; }
private:
    void trip(Fault fault) noexcept;
    Config config_;
    Status status_{};
    bool seen_tick_{false};
    std::uint64_t last_tick_{0};
};

} // namespace app::bench
