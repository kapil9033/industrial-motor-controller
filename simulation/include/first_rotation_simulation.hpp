#pragma once
#include "application/motor_run_executor.hpp"
#include "communication/motor_command_parser.hpp"

namespace simulation {
// This class owns a RAM-only PWM sink. It cannot accept a hardware adapter.
// All times, limits and current samples are synthetic test inputs.
struct FirstRotationConfig {
    mc::PwmSettings pwm{};
    float current_limit_a{0};
    std::uint64_t feedback_timeout_us{0}, hall_timeout_us{0},
        command_timeout_us{0}, run_timeout_us{0};
};
struct FirstRotationInput {
    std::uint64_t now_us{0}, current_timestamp_us{0};
    std::uint8_t hall{0};
    float current_a{0};
    bool current_valid{false}, hardware_trip{false};
};
enum class CommandResult { None, Started, Stopped, Status, Rejected };
struct FirstRotationStatus {
    bool active{false}, fault{false};
    mc::GatePattern pattern{mc::GatePattern::all_off()};
    mc::PwmSettings pwm{};
    unsigned writes{0};
    static constexpr bool physical_output_authorized=false;
};
class FirstRotationSimulation final {
public:
    FirstRotationSimulation(mc::HallDecoder::Sequence sequence,
        const mc::CommutationTable& table, FirstRotationConfig config) noexcept;
    // Executor holds references to owned RAM interfaces: copying would alias the original.
    FirstRotationSimulation(const FirstRotationSimulation&) = delete;
    FirstRotationSimulation& operator=(const FirstRotationSimulation&) = delete;
    // Feed one UART byte; execute only complete commands after checking input.
    CommandResult receive(char byte, const FirstRotationInput& input) noexcept;
    void tick(const FirstRotationInput& input) noexcept;
    FirstRotationStatus status() const noexcept;
private:
    class RamPwm final : public platform::IPwm {
    public:
        bool force_disabled() noexcept override {
            active=false;pattern=mc::GatePattern::all_off();pwm={};return true;
        }
        bool apply(const mc::GatePattern& p,mc::PwmSettings s) noexcept override {
            active=true;pattern=p;pwm=s;++writes;return true;
        }
        bool active{false};
        mc::GatePattern pattern{mc::GatePattern::all_off()};
        mc::PwmSettings pwm{};
        unsigned writes{0};
    };
    class FakeTrip final : public platform::IFaultInput {
    public:
        bool hardware_trip_active() const noexcept override {return active;}
        bool active{false};
    };
    FirstRotationConfig config_;
    RamPwm output_;
    FakeTrip trip_;
    app::SixStepDrive drive_;
    app::MotorRunExecutor executor_;
    communication::MotorCommandParser parser_;
    bool configured_{false},seen_{false};
    std::uint8_t last_hall_{0};
    std::uint64_t last_now_{0},last_edge_{0},last_command_{0},started_{0};
};
}
