#include "pwm_execution_model.hpp"
namespace app::simulation {
PwmExecutionModel::PwmExecutionModel(std::uint8_t motor,std::uint8_t controller,
    mc::PwmTiming timing,std::uint32_t blanking) noexcept
    : mock_(motor,controller),timing_(timing),blanking_(blanking)
{
    valid_=motor && controller && mc::compare_counts(timing,0).has_value() &&
        blanking && blanking<timing.period_counts/2;
    if(valid_) valid_=mock_.initialize()==MOTOR_BACKEND_RESULT_OK;
}
void PwmExecutionModel::trip() noexcept
{
    clear();inhibited_=true;
    (void)mock_.trip(SimulationInhibit::ExternalTrip);
}
PwmModelResult PwmExecutionModel::step(const DriveCommandSnapshot& snapshot,bool authorized,
    std::uint64_t issued,std::uint64_t now,std::uint64_t max_age) noexcept
{
    clear();
    if(inhibited_) return PwmModelResult::Inhibited;
    if(!valid_) return PwmModelResult::InvalidTiming;
    const auto result=mock_.timed_cycle(snapshot,authorized,issued,now,max_age);
    if(result.inhibit!=SimulationInhibit::None) {
        inhibited_=true;return PwmModelResult::Inhibited;
    }
    if(!result.simulated_execution_confirmed) {
        return result.decision.intent==RequestIntent::Disable && result.disable==MOTOR_BACKEND_RESULT_OK
            ? PwmModelResult::Disabled : PwmModelResult::Rejected;
    }
    const auto counts=mc::compare_counts(timing_,static_cast<unsigned>(result.decision.request.duty_cycle));
    if(!counts) {trip();return PwmModelResult::Inhibited;}
    image_={timing_.divider,timing_.period_counts,*counts,blanking_,true};
    return PwmModelResult::Planned;
}
}
