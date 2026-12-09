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
    static_assert(!FeedbackLoopResult::physical_output_authorized);
}
