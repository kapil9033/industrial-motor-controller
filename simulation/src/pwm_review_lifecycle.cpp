#include "pwm_review_lifecycle.hpp"
#include <limits>
namespace app::simulation {
void PwmReviewLifecycle::stop() noexcept
{
    model_.trip();
    snapshot_.image={};
    snapshot_.state=ReviewState::Inhibited;
}
PwmModelResult PwmReviewLifecycle::stage(const SixStepDrive& drive,bool auth,
    std::uint64_t issued,std::uint64_t now,std::uint64_t max_age) noexcept
{
    if(snapshot_.state==ReviewState::Inhibited) return PwmModelResult::Inhibited;
    snapshot_.image={};
    if(snapshot_.revision==std::numeric_limits<std::uint64_t>::max()) {
        stop();return PwmModelResult::Inhibited;
    }
    ++snapshot_.revision;
    const auto r=model_.step(snapshot_command(drive),auth,issued,now,max_age);
    if(r==PwmModelResult::Planned) {
        snapshot_.image=model_.image();
        snapshot_.state=ReviewState::Staged;staged_tick_=now;
    } else if(r==PwmModelResult::Inhibited) stop();
    else snapshot_.state=ReviewState::Idle;
    return r;
}
bool PwmReviewLifecycle::observe_staged(std::uint64_t now) noexcept
{
    if(snapshot_.state!=ReviewState::Staged) return false;
    // No deferred consumption: only observe in the same simulated tick.
    if(now!=staged_tick_) {stop();return false;}
    snapshot_.state=ReviewState::Observed;
    return true;
}
}
