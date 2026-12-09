#include "first_rotation_simulation.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"
#include <cstdlib>
#include <limits>
using namespace simulation;
using Profile=mc::profiles::DB42S03HallProfile;
void check(bool b){if(!b)std::exit(EXIT_FAILURE);}
FirstRotationConfig config(){
    // Arbitrary software fixture values, NOT motor operating settings.
    return {{100U,0.25F},2.0F,100,200,300,1000};
}
CommandResult send(FirstRotationSimulation& s,const char* line,const FirstRotationInput& in){
    CommandResult r=CommandResult::None;
    while(*line){auto n=s.receive(*line++,in);if(n!=CommandResult::None)r=n;}
    return r;
}
int main(){
    FirstRotationSimulation s(Profile::observed_sequence,Profile::commutation_table,config());
    FirstRotationInput in{0,0,6,0.1F,true,false};
    check(!s.status().active);
    check(send(s,"START\n",in)==CommandResult::Started);
    check(s.status().pattern==Profile::commutation_table.forward[0]);
    for(unsigned i=1;i<6;++i){
        in.now_us+=10;in.current_timestamp_us=in.now_us;
        in.hall=Profile::observed_sequence[i];s.tick(in);
        check(s.status().active && s.status().pattern==Profile::commutation_table.forward[i]);
    }
    in.hall=6;in.now_us+=10;in.current_timestamp_us=in.now_us;s.tick(in);
    check(s.status().writes==7);
    s.tick(in);check(s.status().writes==7);
    check(send(s,"STOP\n",in)==CommandResult::Stopped);
    check(!s.status().active);
    check(send(s,"START\n",in)==CommandResult::Started);
    in.current_a=2;s.tick(in);check(s.status().fault&&!s.status().active);
    check(send(s,"START\n",in)==CommandResult::Rejected);
    // Each fault scenario uses a fresh instance; faults are sticky.
    for(unsigned scenario=0;scenario<6;++scenario){
        FirstRotationSimulation f(Profile::observed_sequence,Profile::commutation_table,config());
        FirstRotationInput a{10,10,6,0.1F,true,false};
        check(send(f,"START\n",a)==CommandResult::Started);
        switch(scenario){
        case 0:a.hardware_trip=true;break;
        case 1:a.hall=0;break;
        case 2:a.now_us=110;break;
        case 3:a.now_us=210;a.current_timestamp_us=210;break;
        case 4:a.now_us=9;break;
        case 5:a.current_a=std::numeric_limits<float>::quiet_NaN();break;
        }
        f.tick(a);check(f.status().fault&&!f.status().active);
    }
    for(unsigned scenario=0;scenario<2;++scenario){
        auto cfg=config();cfg.hall_timeout_us=2000;cfg.command_timeout_us=300;
        if(scenario==1)cfg.run_timeout_us=250;
        FirstRotationSimulation f(Profile::observed_sequence,Profile::commutation_table,cfg);
        FirstRotationInput a{0,0,6,0.1F,true,false};
        check(send(f,"START\n",a)==CommandResult::Started);
        a.now_us=scenario==0?300:250;a.current_timestamp_us=a.now_us;
        f.tick(a);check(f.status().fault&&!f.status().active);
    }
    // A late legal Hall edge cannot hide a missed Hall feedback deadline.
    FirstRotationSimulation late(Profile::observed_sequence,Profile::commutation_table,config());
    FirstRotationInput edge{0,0,6,0.1F,true,false};
    check(send(late,"START\n",edge)==CommandResult::Started);
    edge.now_us=200;edge.current_timestamp_us=200;edge.hall=2;
    late.tick(edge);
    check(late.status().fault&&!late.status().active);
    FirstRotationSimulation unconfigured(Profile::observed_sequence,Profile::commutation_table,{});
    check(send(unconfigured,"START\n",{0,0,6,0,true,false})==CommandResult::Rejected);
    static_assert(!FirstRotationStatus::physical_output_authorized);
}
