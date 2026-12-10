#include "application/single_shunt_observation.hpp"
#include <cstdlib>
#include <limits>
using namespace app;
void check(bool b) { if (!b) std::exit(EXIT_FAILURE); }
int main() {
    using S = SingleShuntObservationStatus;
    SingleShuntObservationProfile p{};
    RawCurrentFrame raw{{0,2048,4095},100,true,true};
    auto sample = [&] { return observe_single_shunt(p,raw,110,50); };
    check(sample().status == S::Unconfigured);
    // Synthetic fixture only: rank and calibration are NOT bench assignments.
    p.raw_rank=1; p.adc_resolution_bits=12; p.adc_reference_v=3.0F;
    p.rank_route_verified=p.sample_window_verified=true;
    p.channel.input={1,7,GpioPort::C,1,true,true};
    p.channel.zero_current_code=2048; p.channel.shunt_resistance_ohm=0.1F;
    p.channel.amplifier_gain_v_per_v=10; p.channel.calibration_verified=true;
    check(sample().status==S::Valid && sample().shunt_current_a==0);
    raw.code[1]=2058; check(sample().shunt_current_a>0);
    raw.code[1]=2038; check(sample().shunt_current_a<0);
    raw.code[1]=0; check(sample().status==S::Saturated);
    raw.code[1]=4095; check(sample().status==S::Saturated);
    raw.code[1]=2048;
    raw.valid=false; check(sample().status==S::InvalidRaw); raw.valid=true;
    raw.pwm_synchronized=false; check(sample().status==S::Unsynchronized);
    raw.pwm_synchronized=true;
    raw.timestamp_us=60; check(sample().status==S::InvalidTime);
    raw.timestamp_us=111; check(sample().status==S::InvalidTime);
    raw.timestamp_us=100;
    p.raw_rank=3; check(sample().status==S::Unconfigured); p.raw_rank=1;
    p.adc_resolution_bits=32; check(sample().status==S::Unconfigured); p.adc_resolution_bits=12;
    p.rank_route_verified=false; check(sample().status==S::Unconfigured); p.rank_route_verified=true;
    p.sample_window_verified=false; check(sample().status==S::Unconfigured); p.sample_window_verified=true;
    p.channel.amplifier_gain_v_per_v=std::numeric_limits<float>::infinity();
    check(sample().status==S::Unconfigured);
    static_assert(!SingleShuntObservation::physical_output_authorized);
}
