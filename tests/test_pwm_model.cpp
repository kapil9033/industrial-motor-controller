#include "pwm_execution_model.hpp"
#include <cstdlib>
#include <iostream>
using namespace app;
using namespace app::simulation;
namespace {
void check(bool v,const char* m){if(!v){std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);}}
}
int main(){
    // Synthetic numbers; not a motor operating configuration.
    const auto timing=mc::plan_pwm(1000000,1000);
    check(timing && timing->period_counts==1000 && timing->divider==1,"timing");
    check(!mc::plan_pwm(1000000,333),"nonexact");
    check(!mc::plan_pwm(0,1000) && !mc::plan_pwm(1000,1000),"invalid");
    check(mc::compare_counts(*timing,0)==0 && mc::compare_counts(*timing,1000)==1000,"endpoints");
    check(mc::compare_counts(*timing,333)==333 && !mc::compare_counts(*timing,1001),"duty");
    check(mc::blanking_ticks(1000000,1001)==2 && !mc::blanking_ticks(0,1),"round up");
    static_assert(!Tim1ReviewImage::physical_output_enabled);
    PwmExecutionModel model(1,1,*timing,2);
    // Synthetic commutation snapshot, not DB42S03 phase alignment.
    DriveCommandSnapshot s{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
    check(model.step(s,false,0,0,10)==PwmModelResult::Disabled,"unauthorized");
    check(!model.image().simulated_request,"clear");
    check(model.step(s,true,0,0,10)==PwmModelResult::Planned,"plan");
    check(model.image().compare==400 && model.image().simulated_request,"compare");
    check(model.step(s,true,0,10,10)==PwmModelResult::Inhibited,"expired");
    check(!model.image().simulated_request && model.image().compare==0,"clear on expiry");
    check(model.step(s,true,10,10,10)==PwmModelResult::Inhibited,"sticky");
    PwmExecutionModel fault(2,1,*timing,2);fault.trip();
    check(fault.step(s,true,0,0,10)==PwmModelResult::Inhibited,"external trip");
    PwmExecutionModel invalid(3,1,*timing,500);
    check(invalid.step(s,true,0,0,10)==PwmModelResult::InvalidTiming,"invalid blanking");
    mc::HallDecoder hall({6,2,3,1,5,4});
    check(hall.update(6)==mc::HallUpdate::Baseline,"Hall baseline");
    check(hall.update(2)==mc::HallUpdate::Transition,"Hall transition");
    check(hall.update(0)==mc::HallUpdate::InvalidState,"invalid Hall");
    PwmExecutionModel sensor_fault(4,1,*timing,2);
    s.fault=true;
    check(sensor_fault.step(s,true,0,0,10)==PwmModelResult::Inhibited,"fault snapshot");
    std::cout<<"PASS: non-actuating PWM model\n";
}
