#include "wire_protocol.hpp"
#include <cstdlib>
#include <iostream>
using namespace app;
using namespace app::simulation;
using namespace app::simulation::wire;
namespace {
void check(bool v,const char* m) { if(!v){std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);} }
}
int main()
{
    Command cmd{{1,1,1},10,1,1,0,true,400};
    auto frame=encode(cmd);
    check(frame.has_value(),"encode");
    Command decoded{};
    check(decode(frame->data(),frame->size(),decoded)==WireResult::Ok &&
          decoded.duty_permille==400 && decoded.sequence==1 && decoded.enable,"roundtrip");
    for(std::size_t i=0;i<frame->size();++i) {
        auto bad=*frame; bad[i]^=1U;
        check(decode(bad.data(),bad.size(),decoded)!=WireResult::Ok && decoded.address.motor==0,
              "single bit corruption");
    }
    check(decode(nullptr,40,decoded)==WireResult::BadLength,"null");
    check(decode(frame->data(),39,decoded)==WireResult::BadLength,"short");
    check(decode(frame->data(),41,decoded)==WireResult::BadLength,"long");
    auto invalid=cmd;invalid.duty_permille=1001;
    check(!encode(invalid),"invalid duty");
    invalid=cmd;invalid.enable=false;
    check(!encode(invalid),"nonzero disable");
    ObservedSystem system(StopPolicy::Group);
    check(system.add_motor({{1,1,1},10,1,10})==SchedulerResult::Ok,"bind");
    check(system.add_sensor({1,SensorKind::Legacy,1,SensorUnit::Boolean,100,0})==SensorResult::Ok,"sensor");
    check(system.initialize()==SchedulerResult::Ok,"init");
    check(system.ingest({1,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true},0)==SensorResult::Ok,"feed");
    Loopback link(system);
    const DriveCommandSnapshot active{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
    Reply reply{};
    auto response=link.receive(frame->data(),frame->size(),active,false,0);
    check(decode_reply(response.data(),response.size(),reply)==WireResult::Ok &&
          reply.scheduler==13 && !reply.confirmed,"local authorization required");
    cmd.sequence=2;frame=encode(cmd);
    response=link.receive(frame->data(),frame->size(),active,true,0);
    check(decode_reply(response.data(),response.size(),reply)==WireResult::Ok &&
          reply.confirmed && reply.scheduler==0,"loopback");
    auto bad=*frame;bad[35]^=1;
    response=link.receive(bad.data(),bad.size(),active,true,5);
    check(decode_reply(response.data(),response.size(),reply)==WireResult::Ok &&
          reply.wire==WireResult::BadChecksum && !reply.confirmed && !reply.stopped,"corrupt no dispatch");
    response=link.receive(bad.data(),bad.size(),active,true,10);
    check(decode_reply(response.data(),response.size(),reply)==WireResult::Ok &&
          reply.stopped && !reply.confirmed,"corruption cannot conceal timeout");
    response[8]^=1;
    check(decode_reply(response.data(),response.size(),reply)==WireResult::BadChecksum,"reply corruption");
    std::cout<<"PASS: simulated wire protocol\n";
}
