#include "application/feedback_loop.hpp"
#include <algorithm>
#include "motor_control/finite.hpp"

namespace app {
CalibratedCurrentFrame calibrate_current(const RawCurrentFrame& raw,
    const CurrentSenseConfiguration& c) noexcept
{
    CalibratedCurrentFrame out{};
    if (!raw.valid || c.topology!=CurrentSenseTopology::ThreeShunt || !c.complete()) return out;
    const auto full=(std::uint32_t{1}<<c.adc_resolution_bits)-1U;
    for (std::size_t i=0;i<3;++i) {
        const auto& channel=c.phase_channels[i];
        // Saturated ADC codes are not reliable measurements.
        if (raw.code[i]==0 || raw.code[i]>=full) return {};
        const float denominator=channel.shunt_resistance_ohm*channel.amplifier_gain_v_per_v;
        if (!mc::is_finite(denominator) || denominator<=0) return {};
        const float value=(static_cast<float>(raw.code[i])-channel.zero_current_code)
            *c.adc_reference_v/static_cast<float>(full)/denominator;
        if (!mc::is_finite(value)) return {};
        out.phase_a[i]=value;
        out.amplitude_a=std::max(out.amplitude_a,mc::magnitude(value));
    }
    out.valid=true;
    return out;
}
FeedbackLoop::FeedbackLoop(const StagedMotorRunConfiguration& c) noexcept
    : config_(c),speed_(c.speed_loop.kp_amp_per_rad_per_second,
        c.speed_loop.ki_amp_per_rad_per_second_second,c.current_loop.current_command_limit_a)
{
    ready_=c.complete_for(MotorControlStage::SpeedLoop) &&
        c.current_sense.topology==CurrentSenseTopology::ThreeShunt &&
        c.speed_loop.period_us>=c.current_loop.period_us &&
        c.speed_loop.period_us%c.current_loop.period_us==0 &&
        c.current_loop.period_us==c.current_sense.pwm_sample_period_us &&
        c.timeouts.current_feedback_timeout_us>=c.current_loop.period_us &&
        speed_.configuration_valid() &&
        current_.configure(c.current_loop,c.limits.phase_current_continuous_a,c.limits.max_duty_fraction);
    if (ready_) result_.status=FeedbackStatus::Waiting;
}
FeedbackLoopResult FeedbackLoop::trip(FeedbackStatus status) noexcept {
    ready_=false; current_.reset(); speed_.reset(); result_={status,0,0}; return result_;
}
FeedbackLoopResult FeedbackLoop::update(float rpm,mc::HallSpeedEstimate speed,
    const RawCurrentFrame& raw,std::uint64_t now) noexcept
{
    if (!ready_) return result_;
    if (!mc::is_finite(rpm) || rpm<0 || rpm>config_.speed_loop.max_speed_rpm ||
        !speed.valid || !mc::is_finite(speed.rpm) || speed.rpm<0)
        return trip(FeedbackStatus::InvalidFeedback);
    if (speed.rpm>config_.limits.max_speed_rpm) return trip(FeedbackStatus::LimitExceeded);
    // A raw observation cannot be used as control feedback merely because it has ADC codes.
    if (!raw.valid || !raw.pwm_synchronized || raw.timestamp_us>now ||
        now-raw.timestamp_us>=config_.timeouts.current_feedback_timeout_us)
        return trip(FeedbackStatus::InvalidFeedback);
    const auto calibrated=calibrate_current(raw,config_.current_sense);
    if (!calibrated.valid) return trip(FeedbackStatus::InvalidFeedback);
    if (calibrated.amplitude_a>config_.limits.phase_current_continuous_a)
        return trip(FeedbackStatus::LimitExceeded);
    if (!sampled_) {
        sampled_=true;last_current_=now;last_speed_=now;last_sample_=raw.timestamp_us;
        return result_;
    }
    if (now<last_current_ || raw.timestamp_us<last_sample_)
        return trip(FeedbackStatus::TimingFault);
    const auto elapsed=now-last_current_;
    if (rpm==0) {
        speed_.reset();
        (void)current_.update(0,0,0,config_.timeouts.current_feedback_timeout_us);
        ramped_rpm_=0;result_={FeedbackStatus::Waiting,0,0};
        last_current_=now;last_speed_=now;last_sample_=raw.timestamp_us;
        return result_;
    }
    if (elapsed<config_.current_loop.period_us) return result_;
    if (elapsed!=config_.current_loop.period_us || raw.timestamp_us<=last_sample_)
        return trip(FeedbackStatus::TimingFault);
    last_current_=now;last_sample_=raw.timestamp_us;
    if (now-last_speed_>=config_.speed_loop.period_us) {
        if (now-last_speed_!=config_.speed_loop.period_us) return trip(FeedbackStatus::TimingFault);
        last_speed_=now;
        const float dt=static_cast<float>(config_.speed_loop.period_us)/1000000.0F;
        const float increment=config_.speed_loop.max_acceleration_rpm_per_s*dt;
        if (!mc::is_finite(increment)) return trip(FeedbackStatus::InvalidFeedback);
        ramped_rpm_=std::max(0.0F,std::min(rpm,ramped_rpm_+increment));
        const auto request=speed_.update_from_hall(ramped_rpm_*0.10471975511965977F,speed,dt);
        if (!request.valid) return trip(FeedbackStatus::InvalidFeedback);
        // No regenerative braking or direction reversal in this calculation.
        result_.current_request_a=std::max(0.0F,request.iq_command_a);
    }
    const auto duty=current_.update(result_.current_request_a,calibrated.amplitude_a,
        static_cast<std::uint32_t>(now-raw.timestamp_us),config_.timeouts.current_feedback_timeout_us);
    if (!duty.valid) return trip(FeedbackStatus::InvalidFeedback);
    result_.planned_duty=duty.duty_fraction;result_.status=FeedbackStatus::Ready;
    return result_;
}
}
