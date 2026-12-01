#include "peripheral_supervisor.hpp"
#include <cstdlib>
#include <iostream>
using namespace app;
using namespace app::simulation;
namespace {
void check(bool v,const char* m) { if (!v) { std::cerr<<m<<'\n'; std::exit(EXIT_FAILURE); } }
const DriveCommandSnapshot active{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
const MotorAddress addresses[]{{1,1,1},{2,1,2},{3,2,1},{4,2,2}};
void setup(PeripheralSupervisor& s) {
    check(s.add_sensor({1,SensorKind::Camera,1,SensorUnit::Metres,10,1})==SensorResult::Ok,"camera");
    check(s.add_sensor({2,SensorKind::Lidar,2,SensorUnit::Metres,10,1})==SensorResult::Ok,"lidar");
    check(s.add_sensor({3,SensorKind::Legacy,1,SensorUnit::Boolean,10,0})==SensorResult::Ok,"legacy");
    for(auto a:addresses) check(s.add_motor(a)==RegistryResult::Ok,"motor");
    check(s.initialize()==RegistryResult::Ok,"init");
}
void feed(PeripheralSupervisor& s) {
    check(s.ingest({1,SensorKind::Camera,1,SensorUnit::Metres,1,0,2,true},0)==SensorResult::Ok,"camera data");
    check(s.ingest({2,SensorKind::Lidar,2,SensorUnit::Metres,1,0,2,true},0)==SensorResult::Ok,"lidar data");
    check(s.ingest({3,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true},0)==SensorResult::Ok,"legacy data");
}
}
int main() {
    for (unsigned scenario=0;scenario<3;++scenario) {
        PeripheralSupervisor s(StopPolicy::Independent); setup(s);
        auto r=s.route(addresses[0],active,true,0,0,10);
        check(!r.routed && !s.stopped(),"missing prevents startup");
        feed(s);
        r=s.route(addresses[0],active,false,0,0,10);
        check(r.routed && r.routed->cycle && !r.routed->cycle->simulated_execution_confirmed,"no authority");
        for(auto a:addresses) {
            r=s.route(a,active,true,0,0,10);
            check(r.routed && r.routed->cycle && r.routed->cycle->simulated_execution_confirmed,"four motors");
        }
        if(scenario==0) check(s.poll(10)==SensorResult::Expired,"poll expiry");
        if(scenario==1) check(s.ingest({2,SensorKind::Lidar,2,SensorUnit::Metres,2,1,0.2F,true},1)==SensorResult::Ok,"obstacle");
        if(scenario==2) check(s.ingest({3,SensorKind::Legacy,9,SensorUnit::Boolean,2,1,1,true},1)==SensorResult::MetadataMismatch,"bad metadata");
        check(s.stopped() && s.last_stop().attempted==4,"group stop");
        for(const auto& outcome:s.last_stop().results)
            if(outcome) check(*outcome==MOTOR_BACKEND_RESULT_OK,"disable result");
        r=s.route(addresses[0],active,true,10,10,10);
        check(!r.routed,"no rearm");
    }
    std::cout<<"PASS: peripheral supervisor\n";
}
