#pragma once
#include "pwm_execution_model.hpp"

namespace app::simulation {
// Read-only, host-only interface. No output enable or MMIO implementation.
enum class ReviewState { Idle, Staged, Observed, Inhibited };
struct PwmReviewSnapshot {
    ReviewState state{ReviewState::Idle};
    Tim1ReviewImage image{};
    std::uint64_t revision{};
};
class IPwmReview {
public:
    virtual ~IPwmReview()=default;
    virtual PwmReviewSnapshot observation() const noexcept=0;
};
class PwmReviewLifecycle final : public IPwmReview {
public:
    PwmReviewLifecycle(std::uint8_t motor,std::uint8_t controller,
                       mc::PwmTiming timing,std::uint32_t blanking) noexcept
        : model_(motor,controller,timing,blanking) {}
    PwmReviewLifecycle(const PwmReviewLifecycle&)=delete;
    PwmReviewLifecycle& operator=(const PwmReviewLifecycle&)=delete;
    PwmModelResult stage(const SixStepDrive& drive,bool simulated_authorization,
                        std::uint64_t issued,std::uint64_t now,std::uint64_t max_age) noexcept;
    // Commit means observation of a software image, not device register writes.
    bool observe_staged(std::uint64_t now) noexcept;
    void stop() noexcept;
    PwmReviewSnapshot observation() const noexcept override {return snapshot_;}
private:
    PwmExecutionModel model_;
    PwmReviewSnapshot snapshot_{};
    std::uint64_t staged_tick_{};
};
}
