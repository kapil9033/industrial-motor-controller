#include "hardware_profile_plan.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace app::planning;
using namespace mc::profiles;
namespace {
void check(bool v,const char* m){if(!v){std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);}}
}
int main(){
    auto m=db42s03_inventory();auto b=nucleo_inventory();auto inv=ihm08_inventory();
    static_assert(DB42S03HallProfile::pole_pairs==4);
    static_assert(DB42S03HallProfile::hall_impulses_per_rev==24);
    static_assert(!DB42S03HallProfile::physical_mapping_qualified);
    check(m.pole_pairs && *m.pole_pairs==4,"documented pole pairs");
    check(validate_motor(m)==MotorProfileResult::Complete,"nominal fields complete");
    check(screen(m,b,inv)==Compatibility::NominalMatchOnly,"not physical qualification");
    check(validate_motor(encoder_inventory())==MotorProfileResult::Incomplete,"encoder unknown");
    auto e=encoder_inventory();check(screen(e,b,inv)==Compatibility::Incompatible,"encoder not declared");
    auto bad=m;bad.rated_current_a=std::numeric_limits<float>::quiet_NaN();
    check(validate_motor(bad)==MotorProfileResult::Invalid,"NaN");
    bad=m;bad.hall_sequence=mc::HallDecoder::Sequence{1,1,2,3,4,5};
    check(validate_motor(bad)==MotorProfileResult::Invalid,"bad sequence");
    // All values below are synthetic, never deployed to hardware.
    m.model="synthetic";m.provenance=Provenance::Synthetic;m.pole_pairs=2;
    b={"synthetic-board","A",Provenance::Synthetic,2,true,true};
    inv={"synthetic-inverter","A",Provenance::Synthetic,8.0F,48.0F,15.0F};
    check(screen(m,b,inv)==Compatibility::NominalMatchOnly,"nominal only");
    bad=m;bad.nominal_voltage_v=60.0F;
    check(screen(bad,b,inv)==Compatibility::Incompatible,"voltage");
    bad=m;bad.rated_current_a=20.0F;
    check(screen(bad,b,inv)==Compatibility::Incompatible,"current");
    Plan p{};p.count=4;
    for(unsigned i=0;i<4;++i)p.axes[i]={i+1,i/2+1,i%2+1,m,b,inv};
    check(validate_plan(p)==PlanResult::NominalMatchOnly,"four axes");
    auto q=p;q.axes[1].channel=1;check(validate_plan(q)==PlanResult::DuplicateChannel,"channel");
    q=p;q.axes[1].board.revision="B";check(validate_plan(q)==PlanResult::ConflictingBoard,"board identity");
    q=p;q.axes[3].motor=1;check(validate_plan(q)==PlanResult::DuplicateMotor,"motor");
    q=p;q.axes[3].channel=3;check(validate_plan(q)==PlanResult::InvalidIdentity,"capacity");
    q=p;q.axes[3].motor_profile.pole_pairs.reset();check(validate_plan(q)==PlanResult::Incomplete,"unknown");
    std::cout<<"PASS: offline hardware profile planning\n";
}
