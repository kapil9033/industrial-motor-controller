#include "system_scheduler.hpp"
#include <cstdlib>
#include <iostream>

using namespace app;
using namespace app::simulation;
namespace {
void check(bool v,const char* m) { if (!v) { std::cerr<<m<<'\n'; std::exit(EXIT_FAILURE); } }
const MotorAddress addresses[]{{1,1,1},{2,1,2},{3,2,1},{4,2,2}};
const DriveCommandSnapshot active{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
void setup(SystemScheduler& s) {
    check(s.add_sensor({1,SensorKind::Lidar,1,SensorUnit::Metres,100,1})==SensorResult::Ok,"sensor");
    for(auto a:addresses)
        check(s.add_motor({a,10,1,10})==SchedulerResult::Ok,"bind");
    check(s.add_motor({addresses[0],11,1,10})==SchedulerResult::Duplicate,"duplicate");
    check(s.initialize()==SchedulerResult::Ok,"init");
    check(s.ingest({1,SensorKind::Lidar,1,SensorUnit::Metres,1,0,2,true},0)==SensorResult::Ok,"feed");
}
CommandEnvelope command(MotorAddress a,std::uint64_t seq,std::uint64_t tick) {
    return {a,10,1,seq,tick,active,true};
}
void assert_stop(SystemScheduler& s) {
    check(s.stopped() && s.last_stop().attempted==4,"all stop");
    for(const auto& r:s.last_stop().results)
        if(r) check(*r==MOTOR_BACKEND_RESULT_OK,"disable");
    check(s.submit(command(addresses[0],99,20),20).result==SchedulerResult::Stopped,"no rearm");
}
void test_expiry() {
    SystemScheduler s(StopPolicy::Independent); setup(s);
    for(auto a:addresses)
        check(s.submit(command(a,1,0),0).result==SchedulerResult::Ok,"four start");
    for(unsigned i=1;i<4;++i)
        check(s.submit(command(addresses[i],2,5),5).result==SchedulerResult::Ok,"refresh others");
    check(s.poll(9)==SchedulerResult::Ok,"fresh");
    check(s.poll(10)==SchedulerResult::Expired,"silent motor expires");
    assert_stop(s);
}
void test_rejection() {
    for(unsigned i=0;i<5;++i) {
        SystemScheduler s(StopPolicy::Independent); setup(s);
        check(s.submit(command(addresses[0],1,0),0).result==SchedulerResult::Ok,"start");
        auto cmd=command(addresses[0],2,1);
        SchedulerResult expected=SchedulerResult::IdentityMismatch;
        if(i==0) cmd.source=11;
        if(i==1) cmd.epoch=2;
        if(i==2) {cmd.sequence=1;expected=SchedulerResult::Replay;}
        if(i==3) {cmd.issued=2;expected=SchedulerResult::InvalidTime;}
        if(i==4) cmd.address.channel=3;
        check(s.submit(cmd,1).result==expected,"reject envelope");
        assert_stop(s);
    }
}
void test_other_paths() {
    SystemScheduler s(StopPolicy::Group); setup(s);
    auto cmd=command(addresses[0],1,0); cmd.authorized=false;
    check(s.submit(cmd,0).result==SchedulerResult::ExecutionRejected,"no authorization");
    cmd.authorized=true;
    check(s.submit(cmd,0).result==SchedulerResult::Replay && !s.stopped(),"consumed before arm");
    cmd.sequence=2;
    check(s.submit(cmd,0).result==SchedulerResult::Ok,"fresh sequence");
    check(s.ingest({1,SensorKind::Lidar,1,SensorUnit::Metres,2,10,2,true},10)==SensorResult::Expired,"ingest cannot hide expiry");
    assert_stop(s);
    SystemScheduler b(StopPolicy::Group); setup(b);
    check(b.submit(command(addresses[0],1,5),5).result==SchedulerResult::Ok,"start at 5");
    check(b.poll(4)==SchedulerResult::InvalidTime,"rollback");
    assert_stop(b);
    SystemScheduler z(StopPolicy::Group); setup(z);
    check(z.submit(command(addresses[0],1,0),0).result==SchedulerResult::Ok,"start");
    check(z.ingest({1,SensorKind::Lidar,1,SensorUnit::Metres,2,1,0.2F,true},1)==SensorResult::Ok,"obstacle");
    assert_stop(z);
}
}
int main() {
    test_expiry(); test_rejection(); test_other_paths();
    std::cout<<"PASS: deterministic system scheduler\n";
}
