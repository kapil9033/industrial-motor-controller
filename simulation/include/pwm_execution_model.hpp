#pragma once
#include "motor_control/pwm_timing.hpp"
#include "mock_motor_coordinator.hpp"
namespace app::simulation {
// Symbolic TIM1 review image: no MMIO, no physical bit encodings, no output path.
// Physical output permission is immutable false.
struct Tim1ReviewImage {
    std::uint32_t divider{}, period_counts{}, compare{}, blanking{};
    bool simulated_request{};
    static constexpr bool physical_output_enabled=false;
};
enum class PwmModelResult { Planned, Disabled, InvalidTiming, Inhibited, Rejected };
class PwmExecutionModel final {
public:
    PwmExecutionModel(std::uint8_t motor,std::uint8_t controller,
                      mc::PwmTiming timing,std::uint32_t blanking) noexcept;
    PwmExecutionModel(const PwmExecutionModel&)=delete;
    PwmExecutionModel& operator=(const PwmExecutionModel&)=delete;
    PwmModelResult step(const DriveCommandSnapshot& snapshot,bool authorized,
                        std::uint64_t issued,std::uint64_t now,std::uint64_t max_age) noexcept;
    void trip() noexcept;
    const Tim1ReviewImage& image() const noexcept { return image_; }
    bool inhibited() const noexcept { return inhibited_; }
private:
    void clear() noexcept { image_={}; }
    MockMotorCoordinator mock_;
    mc::PwmTiming timing_;
    std::uint32_t blanking_{};
    Tim1ReviewImage image_{};
    bool valid_{false}, inhibited_{false};
};
}
