#include "session_transport.hpp"
#include <cstdlib>
#include <iostream>
using namespace app;
using namespace app::simulation;
using namespace app::simulation::wire;
namespace {
void check(bool v,const char* m){if(!v){std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);}}
const Command initial{{1,1,1},10,7,1,0,true,400};
const DriveCommandSnapshot local{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
void setup(ObservedSystem& s){
    check(s.add_motor({{1,1,1},10,7,10})==SchedulerResult::Ok,"motor");
    check(s.add_sensor({1,SensorKind::Legacy,1,SensorUnit::Boolean,100,0})==SensorResult::Ok,"sensor");
    check(s.initialize()==SchedulerResult::Ok,"init");
    check(s.ingest({1,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true},0)==SensorResult::Ok,"feed");
}
void correlation(){
    ObservedSystem s(StopPolicy::Group);setup(s);
    CommandQueue q;SessionLoopback link(s);SessionClient client(initial,5);
    check(client.send(initial,q,0)==SessionResult::Ok,"send");
    auto r=link.deliver(q,local,true,0);check(r.has_value(),"delivery");
    SessionReply reply{};check(decode_session_reply(r->data(),r->size(),reply)==WireResult::Ok,"decode");
    check(reply.epoch==7 && reply.source==10 && reply.apply==0 && reply.inhibit==0,"diagnostics");
    auto wrong=reply;wrong.epoch=8;
    check(client.accept(encode_session_reply(wrong),1)==SessionResult::Uncorrelated,"epoch mismatch");
    wrong=reply;wrong.controller=2;
    check(client.accept(encode_session_reply(wrong),1)==SessionResult::Uncorrelated,"controller mismatch");
    auto corrupt=*r;corrupt[20]^=1;
    check(client.accept(corrupt,1)==SessionResult::InvalidReply,"corrupt");
    check(client.accept(*r,4)==SessionResult::Ok,"before deadline");
    check(client.send(initial,q,4)==SessionResult::InvalidCommand,"sequence reuse");
    auto next=initial;next.sequence=2;next.issued=4;
    check(client.send(next,q,4)==SessionResult::Ok,"next");
    r=link.deliver(q,local,false,4);
    check(r && client.accept(*r,4)==SessionResult::RemoteRejected,"authorization revoked");
    check(client.last_reply() && client.last_reply()->disable==0,"disable outcome");
}
void timeouts(){
    ObservedSystem s(StopPolicy::Group);setup(s);
    CommandQueue q;SessionLoopback link(s);SessionClient client(initial,5);
    check(client.send(initial,q,0)==SessionResult::Ok,"send");
    auto r=link.deliver(q,local,true,0);check(r.has_value(),"reply");
    check(client.accept(*r,5)==SessionResult::Timeout && client.locked(),"deadline exact");
    check(client.accept(*r,6)==SessionResult::Locked,"late reply");
    check(client.send(initial,q,6)==SessionResult::Locked,"no retry");
    check(!link.deliver(q,local,true,10) && s.stopped(),"server independently expires");
    SessionClient rollback(initial,5);check(rollback.send(initial,q,3)==SessionResult::Ok,"send rollback");
    check(rollback.poll(2)==SessionResult::ClockInvalid && rollback.locked(),"clock rollback");
}
void version(){
    auto a=encode(initial);auto b=encode_session(initial);Command out{};
    check(a && b && (*b)[2]==2,"versions");
    check(decode(b->data(),b->size(),out)==WireResult::BadHeader,"v1 rejects v2");
    check(decode_session(a->data(),a->size(),out)==WireResult::BadHeader,"v2 rejects v1");
    check(decode_session(b->data(),b->size(),out)==WireResult::Ok && out.epoch==7,"v2 decode");
}
}
int main(){version();correlation();timeouts();std::cout<<"PASS: session lifecycle\n";}
