#include "system_diagnostics.hpp"
#include <iostream>
#include <string_view>

using namespace app;
using namespace app::simulation;
namespace {
bool run(std::string_view scenario)
{
    ObservedSystem system(StopPolicy::Group);
    const MotorAddress motors[]{{1,1,1},{2,1,2},{3,2,1},{4,2,2}};
    const DriveCommandSnapshot active{DriveState::Active,false,
        {{true,false},{false,false},{false,true}},0.4F};
    if(system.add_sensor({1,SensorKind::Lidar,1,SensorUnit::Metres,100,1})!=SensorResult::Ok)
        return false;
    for(auto a:motors)
        if(system.add_motor({a,10,1,10})!=SchedulerResult::Ok) return false;
    if(system.initialize()!=SchedulerResult::Ok ||
       system.ingest({1,SensorKind::Lidar,1,SensorUnit::Metres,1,0,2,true},0)!=SensorResult::Ok)
        return false;
    for(auto a:motors)
        if(system.submit({a,10,1,1,0,active,true},0).result!=SchedulerResult::Ok) return false;
    if(scenario=="nominal") {
        if(system.poll(5)!=SchedulerResult::Ok || system.stopped()) return false;
    } else if(scenario=="timeout") {
        if(system.poll(10)!=SchedulerResult::Expired || !system.stopped()) return false;
    } else if(scenario=="obstacle") {
        if(system.ingest({1,SensorKind::Lidar,1,SensorUnit::Metres,2,1,0.2F,true},1)!=SensorResult::Ok ||
           !system.stopped()) return false;
    } else if(scenario=="replay") {
        if(system.submit({motors[0],10,1,1,1,active,true},1).result!=SchedulerResult::Replay ||
           !system.stopped()) return false;
    } else return false;
    if(scenario!="nominal") {
        const auto* event=system.log().at(system.log().size()-1);
        if(!event || !event->stop || event->stop->attempted!=4) return false;
        for(std::size_t i=0;i<4;++i)
            if(event->stop->results[i]!=MOTOR_BACKEND_RESULT_OK) return false;
        if(system.submit({motors[0],10,1,2,11,active,true},11).result!=SchedulerResult::Stopped)
            return false;
    }
    system.log().write_csv(std::cout);
    return system.log().dropped()==0 && std::cout.good();
}
}
int main(int argc,char** argv)
{
    if(argc!=2) {
        std::cerr<<"usage: system_scenario_runner nominal|timeout|obstacle|replay\n";
        return 2;
    }
    if(!run(argv[1])) { std::cerr<<"scenario failed or unknown\n"; return 1; }
    return 0;
}
