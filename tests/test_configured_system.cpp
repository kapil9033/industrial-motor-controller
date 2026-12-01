#include "datagram_adapter.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace app;
using namespace app::simulation;
namespace {
void check(bool v,const char* m){if(!v){std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);}}
SystemConfiguration fixture(){
    SystemConfiguration c{};
    c.motor_count=4;c.sensor_count=1;
    for(std::uint8_t i=1;i<=4;++i)c.motors[i-1]={{i,1,i},10,7,10};
    c.sensors[0]={1,SensorKind::Legacy,1,SensorUnit::Boolean,100,0};
    return c;
}
void validation(){
    auto c=fixture();check(validate_configuration(c)==ConfigResult::Ok,"fixture");
    c.motor_count=9;check(validate_configuration(c)==ConfigResult::InvalidCount,"bounds");
    c=fixture();c.motors[1].address.motor=1;check(validate_configuration(c)==ConfigResult::DuplicateMotor,"motor collision");
    c=fixture();c.motors[1].address.channel=1;check(validate_configuration(c)==ConfigResult::DuplicateResource,"resource collision");
    c=fixture();c.sensors[0].minimum_clearance_m=std::numeric_limits<float>::quiet_NaN();
    check(validate_configuration(c)==ConfigResult::InvalidSensor,"NaN");
    ConfiguredSystem invalid(c);
    check(invalid.result()==ConfigResult::InvalidSensor && invalid.poll(0)==SchedulerResult::NotReady,"no partial initialization");
}
void adapter(){
    const auto c=fixture();ConfiguredSystem s(c);check(s.result()==ConfigResult::Ok,"configuration");
    check(s.ingest({1,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true},0)==SensorResult::Ok,"feed");
    DatagramAdapter a(s);
    LocalCommandContext local{{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F},false};
    wire::Command command{{1,1,1},10,7,1,0,true,400};
    auto frame=wire::encode_session(command);check(frame.has_value(),"encode");
    check(a.receive(frame->data(),frame->size(),local,0).result==AdapterResult::Rejected,"local authorization");
    local.authorized=true;
    for(std::uint8_t i=1;i<=4;++i){
        command.address={i,1,i};command.sequence=2;
        frame=wire::encode_session(command);
        auto r=a.receive(frame->data(),frame->size(),local,0);
        check(r.result==AdapterResult::Accepted && r.cycle.has_value(),"four routes");
    }
    auto bad=*frame;bad[20]^=1;
    check(a.receive(bad.data(),bad.size(),local,10).result==AdapterResult::Malformed && s.stopped(),"bad frame cannot conceal expiry");
    const auto report=s.stop(11);check(report.attempted==4,"stop evidence");
    for(std::size_t i=0;i<4;++i)check(report.results[i]==MOTOR_BACKEND_RESULT_OK,"disable");
    check(a.receive(frame->data(),frame->size(),local,11).result==AdapterResult::Rejected,"no restart");
}
}
int main(){validation();adapter();std::cout<<"PASS: configuration and datagram boundary\n";}
