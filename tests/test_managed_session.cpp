#include "managed_session.hpp"
#include <cstdlib>
#include <iostream>
using namespace app;
using namespace app::simulation;
using namespace app::simulation::wire;
namespace {
void check(bool v,const char* m){if(!v){std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);}}
const Command cmd{{1,1,1},10,7,1,0,true,400};
const DriveCommandSnapshot local{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
void setup(ManagedSession& s){
    for(std::uint8_t i=1;i<=4;++i)
        check(s.add_motor({{i,1,i},10,7,10})==SchedulerResult::Ok,"motor");
    check(s.add_sensor({1,SensorKind::Legacy,1,SensorUnit::Boolean,100,0})==SensorResult::Ok,"sensor");
    check(s.initialize()==SchedulerResult::Ok,"init");
    check(s.ingest({1,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true},0)==SensorResult::Ok,"feed");
}
void assert_stop(ManagedSession& s,std::size_t cancelled){
    check(s.stopped() && s.queued()==0,"latched empty");
    const auto& report=s.stop(20);
    check(report.cancelled==cancelled && report.report.attempted==4,"stop evidence");
    for(std::size_t i=0;i<4;++i)check(report.report.results[i]==MOTOR_BACKEND_RESULT_OK,"disable");
    check(s.send(cmd,20)==SessionResult::Locked,"no restart");
    check(!s.deliver(local,true,20),"no delivery");
}
}
int main(){
    {
        ManagedSession s(cmd,5);setup(s);
        check(s.send(cmd,0)==SessionResult::Ok && s.queued()==1,"queued");
        check(!s.deliver(local,true,5),"deadline cancels before delivery");
        assert_stop(s,1);
        for(std::size_t i=0;i<s.log().size();++i)
            check(s.log().at(i)->kind!=EventKind::Command,"never dispatched");
    }
    {
        ManagedSession s(cmd,5);setup(s);
        check(s.send(cmd,0)==SessionResult::Ok,"send");
        auto reply=s.deliver(local,true,0);check(reply.has_value(),"delivered");
        check(s.poll(5)==SessionResult::Timeout,"lost reply");
        check(s.accept(*reply,6)==SessionResult::Locked,"late reply");
        assert_stop(s,0);
    }
    {
        ManagedSession s(cmd,5);setup(s);
        check(s.send(cmd,0)==SessionResult::Ok,"send");
        s.stop(1);const auto n=s.log().size();s.stop(2);
        check(s.log().size()==n,"idempotent stop");
        assert_stop(s,1);
    }
    {
        ManagedSession s(cmd,5);setup(s);
        check(s.send(cmd,1)==SessionResult::Ok,"send");
        check(s.poll(0)==SessionResult::ClockInvalid,"rollback");
        assert_stop(s,1);
    }
    {
        ManagedSession s(cmd,5);setup(s);
        check(s.send(cmd,0)==SessionResult::Ok,"send");
        auto reply=s.deliver(local,true,0);check(reply.has_value(),"deliver");
        check(s.accept(*reply,1)==SessionResult::Ok,"accept");
        check(!s.stopped(),"normal");
        auto next=cmd;next.sequence=2;next.issued=9;
        check(s.send(next,9)==SessionResult::Ok,"refresh queued");
        check(!s.deliver(local,true,10),"server expiry precedes dispatch");
        assert_stop(s,1);
    }
    std::cout<<"PASS: managed session lifecycle\n";
}
