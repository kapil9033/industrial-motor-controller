#include "queued_transport.hpp"
#include <cstdlib>
#include <iostream>
using namespace app;
using namespace app::simulation;
using namespace app::simulation::wire;
namespace {
void check(bool v,const char* m){if(!v){std::cerr<<m<<'\n';std::exit(EXIT_FAILURE);}}
template<std::size_t N> void checksum(std::array<std::uint8_t,N>& b) {
    // Independent MSB-first polynomial with reflected input/output.
    std::uint32_t r=0xffffffffU;
    for(std::size_t i=0;i<N-4;++i)
        for(unsigned j=0;j<8;++j){
            const bool bit=((r>>31U)^((b[i]>>j)&1U))!=0;
            r<<=1U; if(bit)r^=0x04c11db7U;
        }
    std::uint32_t v=0;
    for(unsigned i=0;i<32;++i){v=(v<<1U)|(r&1U);r>>=1U;}
    v^=0xffffffffU;
    for(unsigned i=0;i<4;++i)b[N-4+i]=static_cast<std::uint8_t>(v>>(8U*i));
}
void vectors(){
    const CommandFrame golden{{0x49,0x4d,0x01,0x01,0x01,0x02,0x03,0x01,0x34,0x12,0x08,0x07,0x06,0x05,0x04,0x03,0x02,0x01,0x18,0x17,0x16,0x15,0x14,0x13,0x12,0x11,0x28,0x27,0x26,0x25,0x24,0x23,0x22,0x21,0x90,0x01,0xa1,0x3f,0xfa,0x2c}};
    const ReplyFrame response{{0x49,0x4d,0x01,0x02,0x00,0x01,0x00,0x01,0x18,0x17,0x16,0x15,0x14,0x13,0x12,0x11,0x00,0x00,0x00,0x00,0xc8,0x96,0xd6,0x1b}};
    const Command cmd{{1,2,3},0x1234,0x0102030405060708ULL,0x1112131415161718ULL,0x2122232425262728ULL,true,400};
    check(encode(cmd)==golden,"command golden");
    check(encode_reply({WireResult::Ok,1,cmd.sequence,0,true,false})==response,"reply golden");
    auto verify=golden;checksum(verify);check(verify==golden,"independent CRC");
    for(auto offset:std::array<std::size_t,5>{{4,5,6,7,35}}){
        auto bad=golden;bad[offset]=offset==7?2:offset==35?255:0;checksum(bad);
        Command out{};check(decode(bad.data(),bad.size(),out)==WireResult::BadField,"valid CRC bad field");
    }
    auto bad=response;bad[16]=1;checksum(bad);Reply r{};
    check(decode_reply(bad.data(),bad.size(),r)==WireResult::BadField,"reserved reply");
}
void queue_test(){
    CommandQueue q;
    for(unsigned i=0;i<8;++i){CommandFrame f{};f[0]=static_cast<std::uint8_t>(i);check(q.push(f),"fill");}
    check(!q.push({}),"full");
    for(unsigned i=0;i<4;++i)check(q.pop()->at(0)==i,"FIFO");
    for(unsigned i=8;i<12;++i){CommandFrame f{};f[0]=static_cast<std::uint8_t>(i);check(q.push(f),"wrap");}
    for(unsigned i=4;i<12;++i)check(q.pop()->at(0)==i,"wrapped FIFO");
    check(!q.pop(),"empty");
}
void integration(){
    ObservedSystem s(StopPolicy::Group);
    check(s.add_motor({{1,1,1},10,1,10})==SchedulerResult::Ok,"motor");
    check(s.add_sensor({1,SensorKind::Legacy,1,SensorUnit::Boolean,100,0})==SensorResult::Ok,"sensor");
    check(s.initialize()==SchedulerResult::Ok,"init");
    check(s.ingest({1,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true},0)==SensorResult::Ok,"feed");
    CommandQueue q;DiagnosticClient client;QueuedLoopback link(s);
    Command cmd{{1,1,1},10,1,1,0,true,400};
    const DriveCommandSnapshot local{DriveState::Active,false,{{true,false},{false,false},{false,true}},0.4F};
    check(client.send(cmd,q)==ClientResult::Ok && client.pending(),"send");
    check(client.send(cmd,q)==ClientResult::Busy,"one outstanding");
    check(client.accept(encode_reply({WireResult::Ok,2,1,0,true,false}))==ClientResult::Uncorrelated,"wrong motor");
    auto r=link.deliver(q,local,true,0);check(r.has_value(),"deliver");
    auto corrupt=*r;corrupt[8]^=1;check(client.accept(corrupt)==ClientResult::InvalidReply,"corrupt reply");
    check(client.accept(*r)==ClientResult::Ok && !client.pending(),"correlated");
    check(client.accept(*r)==ClientResult::NoPending,"duplicate reply");
    cmd.sequence=2;cmd.issued=1;check(client.send(cmd,q)==ClientResult::Ok,"queued refresh");
    r=link.deliver(q,local,true,10);
    check(r && client.accept(*r)==ClientResult::RemoteRejected && s.stopped(),"delayed cannot hide expiry");
    check(!link.deliver(q,local,true,11),"empty poll");
}
}
int main(){vectors();queue_test();integration();std::cout<<"PASS: queued transport and conformance\n";}
