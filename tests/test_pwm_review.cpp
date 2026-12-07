#include "pwm_review_lifecycle.hpp"
#include <cstdlib>
#include <iostream>
using namespace app;
using namespace app::simulation;
namespace {
void check(bool ok,const char* msg){if(!ok){std::cerr<<msg<<'\n';std::exit(EXIT_FAILURE);}}
}
int main(){
    const auto timing=mc::plan_pwm(1000000,1000);
    check(timing.has_value(),"synthetic timing");
    const mc::HallDecoder::Sequence seq{1,3,2,6,4,5};
    SixStepDrive drive(seq);
    // Deliberately artificial table with repeated logical entries. Not a motor map.
    mc::CommutationTable table{};
    const mc::GatePattern fixture{{true,true},{false,false},{false,true}};
    table.forward.fill(fixture);table.reverse.fill(fixture);
    check(drive.configure_commutation(table),"fixture table");
    check(drive.set_pwm({1000,0.4F}),"fixture timing");
    check(drive.arm_motor_run({
        true,true,true,true,true,true,true,true,true,true
    }),"arm synthetic PWM fixture");
    drive.sample_hall(seq[0]);
    check(drive.start(true,true,true),"software state only");
    PwmReviewLifecycle review(1,1,*timing,2);
    for(std::size_t i=0;i<seq.size();++i){
        drive.sample_hall(seq[i]);
        check(review.stage(drive,true,i,i,10)==PwmModelResult::Planned,"stage");
        check(review.observation().state==ReviewState::Staged,"staged");
        check(review.observe_staged(i),"same tick observation");
        check(review.observation().image.compare==400,"compare");
        check(!review.observe_staged(i),"no duplicate observation");
    }
    drive.sample_hall(0);
    check(review.stage(drive,true,6,6,10)==PwmModelResult::Inhibited,"invalid Hall");
    check(review.observation().state==ReviewState::Inhibited &&
          !review.observation().image.simulated_request,"clear");
    check(review.stage(drive,true,7,7,10)==PwmModelResult::Inhibited,"sticky");
    SixStepDrive other(seq);
    check(other.configure_commutation(table) && other.set_pwm({1000,0.4F}),"setup");
    check(other.arm_motor_run({
        true,true,true,true,true,true,true,true,true,true
    }),"arm second synthetic PWM fixture");
    other.sample_hall(seq[0]);check(other.start(true,true,true),"start");
    PwmReviewLifecycle stale(2,1,*timing,2);
    check(stale.stage(other,true,0,0,10)==PwmModelResult::Planned,"stage");
    check(!stale.observe_staged(1) && stale.observation().state==ReviewState::Inhibited,"stale image");
    PwmReviewLifecycle stopped(3,1,*timing,2);
    check(stopped.stage(other,true,0,0,10)==PwmModelResult::Planned,"stage");
    stopped.stop();check(!stopped.observe_staged(0),"stop");
    static_assert(!Tim1ReviewImage::physical_output_enabled);
    std::cout<<"PASS: Hall-to-symbolic-PWM lifecycle\n";
}
