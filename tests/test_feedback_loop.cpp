#include "application/feedback_loop.hpp"
#include <cstdlib>
#include <cmath>
using namespace app;
void check(bool b){if(!b)std::exit(EXIT_FAILURE);}
int main(){
    StagedMotorRunConfiguration c{};
    RawCurrentFrame raw{{2048,2048,2048},0,true};
    check(!calibrate_current(raw,c.current_sense).valid);
    FeedbackLoop empty(c);
    check(empty.update(0,{},raw,0).status==FeedbackStatus::Unconfigured);
    // Synthetic calibration fixture; not hardware values.
    auto& s=c.current_sense;
    s.topology=CurrentSenseTopology::ThreeShunt;s.adc_resolution_bits=12;
    s.adc_reference_v=3.0F;s.pwm_sample_period_us=50;s.sample_delay_ns=100;
    s.sample_window_cycles=1;s.pwm_sample_trigger_verified=true;
    for(unsigned i=0;i<3;++i){
        auto& ch=s.phase_channels[i];
        ch.input={1,static_cast<std::uint8_t>(i+1),GpioPort::A,static_cast<std::uint8_t>(i),true,true};
        ch.zero_current_code=2048;ch.shunt_resistance_ohm=0.1F;
        ch.amplifier_gain_v_per_v=10;ch.calibration_verified=true;
    }
    auto v=calibrate_current(raw,s);check(v.valid && v.amplitude_a==0);
    raw.code[1]=2058;v=calibrate_current(raw,s);check(v.valid && v.phase_a[1]>0);
    raw.code[2]=4095;check(!calibrate_current(raw,s).valid);
    // Fully populated synthetic fixture exercises the cascade, not hardware qualification.
    c.stage=MotorControlStage::SpeedLoop;
    c.commutation_table_qualified=c.hall_mapping_verified=true;
    c.bus_voltage_monitor_verified=c.timer_break_verified=c.mechanical_guard_verified=true;
    c.independent_inhibit={true,true,true};
    c.overcurrent_trip={GpioPort::A,6,TripPolarity::ActiveLow,0.8F,true,true,true};
    c.limits.supply_transient_duration_ms=100;
    c.limits.phase_current_continuous_a=0.5F;
    c.limits.phase_current_transient_a=0.8F;
    c.limits.max_duty_fraction=0.1F;
    c.limits.max_speed_rpm=500;
    c.limits.max_acceleration_rpm_per_s=1000;
    c.limits.max_run_duration_ms=1000;
    c.current_loop={0.2F,0.1F,0.4F,0.1F,50,true};
    c.speed_loop={0.2F,0.1F,500,1000,100,true};
    c.timeouts={1000,100,100};
    check(c.complete_for(MotorControlStage::SpeedLoop));
    raw={{2048,2048,2048},0,true,true};
    FeedbackLoop loop(c);
    check(loop.update(100,{0,true},raw,0).status==FeedbackStatus::Waiting);
    raw.timestamp_us=50;
    check(loop.update(100,{0,true},raw,50).status==FeedbackStatus::Ready);
    raw.timestamp_us=100;
    auto result=loop.update(100,{0,true},raw,100);
    check(result.status==FeedbackStatus::Ready && result.current_request_a>0 &&
          result.planned_duty>0 && result.planned_duty<=c.limits.max_duty_fraction);
    // Duplicate update in the same time slot must not integrate twice.
    check(loop.update(100,{0,true},raw,100).planned_duty==result.planned_duty);
    check(loop.update(0,{0,true},raw,100).planned_duty==0);
    // A missed current-control deadline latches a calculation fault.
    raw.timestamp_us=151;
    check(loop.update(100,{0,true},raw,151).status==FeedbackStatus::TimingFault);
    raw.timestamp_us=200;
    check(loop.update(100,{0,true},raw,200).planned_duty==0);
    // Valid raw codes are still not synchronized current feedback.
    FeedbackLoop unsynchronized(c);
    raw.pwm_synchronized=false;
    check(unsynchronized.update(100,{0,true},raw,200).status==FeedbackStatus::InvalidFeedback);
    raw.pwm_synchronized=true;
    FeedbackLoop stale(c);
    check(stale.update(100,{0,true},raw,300).status==FeedbackStatus::InvalidFeedback);
    FeedbackLoop overcurrent(c);
    raw.code[0]=4000;
    check(overcurrent.update(100,{0,true},raw,200).status==FeedbackStatus::LimitExceeded);
    static_assert(!FeedbackLoopResult::physical_output_authorized);
}
