#include "system_diagnostics.hpp"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace app;
using namespace app::simulation;
namespace {
void check(bool v,const char* m) { if(!v) {std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);} }
}
int main()
{
    EventLog bounded;
    for(std::size_t i=0;i<EventLog::capacity+3;++i) {
        DiagnosticEvent e{}; e.tick=i; bounded.append(e);
    }
    check(bounded.size()==EventLog::capacity && bounded.dropped()==3,"bounded log");
    check(bounded.at(0)->tick==0 && bounded.at(EventLog::capacity)==nullptr,"chronology");
    ObservedSystem s(StopPolicy::Group);
    check(s.add_sensor({1,SensorKind::Legacy,1,SensorUnit::Boolean,100,0})==SensorResult::Ok,"sensor");
    check(s.add_motor({{1,1,1},10,1,10})==SchedulerResult::Ok,"motor");
    check(s.initialize()==SchedulerResult::Ok,"init");
    check(s.ingest({1,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true},0)==SensorResult::Ok,"feed");
    const DriveCommandSnapshot active{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
    check(s.submit({{1,1,1},10,1,1,0,active,true},0).result==SchedulerResult::Ok,"command");
    check(s.poll(10)==SchedulerResult::Expired,"timeout");
    check(s.poll(11)==SchedulerResult::Stopped,"sticky");
    check(s.log().size()==5,"event count");
    const auto* cmd=s.log().at(2);
    check(cmd && cmd->confirmed && cmd->motor==1 && cmd->sequence==1 &&
          cmd->apply==MOTOR_BACKEND_RESULT_OK && !cmd->disable,"command evidence");
    const auto* stop=s.log().at(3);
    check(stop && stop->stop && stop->stop->attempted==1 &&
          stop->stop->results[0]==MOTOR_BACKEND_RESULT_OK,"stop evidence");
    check(!s.log().at(4)->stop,"no duplicate transition");
    std::ostringstream a,b;
    s.log().write_csv(a); s.log().write_csv(b);
    check(a.str()==b.str() && a.str().find("stop_slot_0")!=std::string::npos,"deterministic CSV");
    std::cout<<"PASS: system diagnostics\n";
}
