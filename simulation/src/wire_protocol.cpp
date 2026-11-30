#include "session_transport.hpp"

namespace app::simulation::wire {
namespace {
void put(std::uint8_t* p,std::uint64_t value,std::size_t n) noexcept
{
    for(std::size_t i=0;i<n;++i) {
        p[i]=static_cast<std::uint8_t>(value & 255U);
        value >>= 8U;
    }
}
std::uint64_t get(const std::uint8_t* p,std::size_t n) noexcept
{
    std::uint64_t value=0;
    for(std::size_t i=0;i<n;++i) value |= static_cast<std::uint64_t>(p[i]) << (8U*i);
    return value;
}
std::uint32_t crc(const std::uint8_t* p,std::size_t n) noexcept
{
    std::uint32_t value=0xffffffffU;
    for(std::size_t i=0;i<n;++i) {
        value ^= p[i];
        for(unsigned j=0;j<8;++j)
            value=(value>>1U)^((value&1U)?0xedb88320U:0U);
    }
    return value^0xffffffffU;
}
bool valid(const Command& c) noexcept
{
    return c.address.motor && c.address.controller && c.address.channel &&
        c.source && c.epoch && c.sequence && c.duty_permille<=1000U &&
        (c.enable || c.duty_permille==0U);
}
bool header(const std::uint8_t* b,std::uint8_t type) noexcept
{
    return b[0]==0x49U && b[1]==0x4dU && b[2]==1U && b[3]==type;
}
std::uint8_t result_code(SchedulerResult r) noexcept
{
    switch(r) {
    case SchedulerResult::Ok: return 0;
    case SchedulerResult::InvalidConfig: return 1;
    case SchedulerResult::Duplicate: return 2;
    case SchedulerResult::Full: return 3;
    case SchedulerResult::Sealed: return 4;
    case SchedulerResult::NotReady: return 5;
    case SchedulerResult::Stopped: return 6;
    case SchedulerResult::UnknownMotor: return 7;
    case SchedulerResult::IdentityMismatch: return 8;
    case SchedulerResult::Replay: return 9;
    case SchedulerResult::InvalidTime: return 10;
    case SchedulerResult::Expired: return 11;
    case SchedulerResult::PeripheralBlocked: return 12;
    case SchedulerResult::ExecutionRejected: return 13;
    }
    return 255;
}
std::uint8_t reason_code(RequestReason r) noexcept
{
    switch(r) {
    case RequestReason::Accepted: return 0;
    case RequestReason::NotActive: return 1;
    case RequestReason::Fault: return 2;
    case RequestReason::Unauthorized: return 3;
    case RequestReason::InvalidMotor: return 4;
    case RequestReason::InvalidState: return 5;
    case RequestReason::AllOff: return 6;
    case RequestReason::InvalidPattern: return 7;
    case RequestReason::InvalidDuty: return 8;
    }
    return 254; // unmapped value: decoder rejects
}
std::uint8_t backend_code(motor_backend_result_t r) noexcept
{
    switch(r) {
    case MOTOR_BACKEND_RESULT_OK: return 0;
    case MOTOR_BACKEND_RESULT_INVALID_REQUEST: return 1;
    case MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT: return 2;
    case MOTOR_BACKEND_RESULT_EXECUTION_FAILURE: return 3;
    case MOTOR_BACKEND_RESULT_HARDWARE_FAULT: return 4;
    case MOTOR_BACKEND_RESULT_UNSUPPORTED: return 5;
    }
    return 254; // unmapped value: decoder rejects
}
std::uint8_t inhibit_code(SimulationInhibit r) noexcept
{
    switch(r) {
    case SimulationInhibit::None: return 0;
    case SimulationInhibit::DriveFault: return 1;
    case SimulationInhibit::CommandExpired: return 2;
    case SimulationInhibit::ClockInvalid: return 3;
    case SimulationInhibit::ExternalTrip: return 4;
    case SimulationInhibit::BackendFailure: return 5;
    }
    return 254; // unmapped value: decoder rejects
}
}
std::optional<CommandFrame> encode(const Command& c) noexcept
{
    if(!valid(c)) return std::nullopt;
    CommandFrame b{};
    b[0]=0x49; b[1]=0x4d; b[2]=1; b[3]=1;
    b[4]=c.address.motor; b[5]=c.address.controller; b[6]=c.address.channel;
    b[7]=static_cast<std::uint8_t>(c.enable);
    put(b.data()+8,c.source,2); put(b.data()+10,c.epoch,8);
    put(b.data()+18,c.sequence,8); put(b.data()+26,c.issued,8);
    put(b.data()+34,c.duty_permille,2);
    put(b.data()+36,crc(b.data(),36),4);
    return b;
}
WireResult decode(const std::uint8_t* b,std::size_t n,Command& out) noexcept
{
    out={};
    if(!b || n!=CommandFrame{}.size()) return WireResult::BadLength;
    if(!header(b,1)) return WireResult::BadHeader;
    if(get(b+36,4)!=crc(b,36)) return WireResult::BadChecksum;
    if(b[7]>1) return WireResult::BadField;
    Command c{{b[4],b[5],b[6]},static_cast<std::uint16_t>(get(b+8,2)),
        get(b+10,8),get(b+18,8),get(b+26,8),b[7]==1,
        static_cast<std::uint16_t>(get(b+34,2))};
    if(!valid(c)) return WireResult::BadField;
    out=c; return WireResult::Ok;
}
ReplyFrame encode_reply(const Reply& r) noexcept
{
    ReplyFrame b{};
    b[0]=0x49;b[1]=0x4d;b[2]=1;b[3]=2;
    b[4]=static_cast<std::uint8_t>(r.wire); b[5]=r.motor;
    b[6]=r.scheduler; b[7]=static_cast<std::uint8_t>((r.confirmed?1U:0U)|(r.stopped?2U:0U));
    put(b.data()+8,r.sequence,8);
    put(b.data()+20,crc(b.data(),20),4);
    return b;
}
WireResult decode_reply(const std::uint8_t* b,std::size_t n,Reply& out) noexcept
{
    out={};
    if(!b || n!=ReplyFrame{}.size()) return WireResult::BadLength;
    if(!header(b,2)) return WireResult::BadHeader;
    if(get(b+20,4)!=crc(b,20)) return WireResult::BadChecksum;
    if(b[4]>4 || (b[6]>13 && b[6]!=255) || b[7]>3 || get(b+16,4)!=0)
        return WireResult::BadField;
    const bool confirmed=(b[7]&1U)!=0, stopped=(b[7]&2U)!=0;
    if((b[4]==0 && (!b[5] || !get(b+8,8) || b[6]==255)) ||
       (b[4]!=0 && (b[5] || get(b+8,8) || b[6]!=255 || confirmed)) ||
       (confirmed && (b[6]!=0 || stopped))) return WireResult::BadField;
    out={static_cast<WireResult>(b[4]),b[5],get(b+8,8),b[6],confirmed,stopped};
    return WireResult::Ok;
}
ReplyFrame Loopback::receive(const std::uint8_t* bytes,std::size_t length,
                             const DriveCommandSnapshot& local,bool authorized,
                             std::uint64_t now) noexcept
{
    Command command{};
    Reply reply{};
    reply.wire=decode(bytes,length,command);
    if(reply.wire!=WireResult::Ok) {
        // Malformed datagrams do not refresh commands; still evaluate time.
        (void)system_.poll(now);
        reply.stopped=system_.stopped();
        return encode_reply(reply);
    }
    auto snapshot=local;
    snapshot.duty=static_cast<float>(command.duty_permille)/1000.0F;
    const auto result=system_.submit({command.address,command.source,command.epoch,
        command.sequence,command.issued,snapshot,authorized && command.enable},now);
    reply.motor=command.address.motor; reply.sequence=command.sequence;
    reply.scheduler=result_code(result.result);
    reply.stopped=system_.stopped();
    if(result.supervised && result.supervised->routed && result.supervised->routed->cycle)
        reply.confirmed=result.supervised->routed->cycle->simulated_execution_confirmed;
    return encode_reply(reply);
}
std::optional<CommandFrame> encode_session(const Command& command) noexcept
{
    auto b=encode(command);
    if(b) { (*b)[2]=2; put(b->data()+36,crc(b->data(),36),4); }
    return b;
}
WireResult decode_session(const std::uint8_t* b,std::size_t n,Command& out) noexcept
{
    out={};
    if(!b || n!=40) return WireResult::BadLength;
    if(b[0]!=0x49 || b[1]!=0x4d || b[2]!=2 || b[3]!=1) return WireResult::BadHeader;
    if(get(b+36,4)!=crc(b,36)) return WireResult::BadChecksum;
    CommandFrame copy{};
    for(std::size_t i=0;i<36;++i) copy[i]=b[i];
    copy[2]=1; put(copy.data()+36,crc(copy.data(),36),4);
    return decode(copy.data(),copy.size(),out);
}
SessionReplyFrame encode_session_reply(const SessionReply& r) noexcept
{
    SessionReplyFrame b{};
    b[0]=0x49;b[1]=0x4d;b[2]=2;b[3]=2;
    b[4]=static_cast<std::uint8_t>(r.outcome.wire); b[5]=r.outcome.motor;
    b[6]=r.outcome.scheduler;
    b[7]=static_cast<std::uint8_t>((r.outcome.confirmed?1U:0U)|(r.outcome.stopped?2U:0U));
    put(b.data()+8,r.outcome.sequence,8);
    b[16]=r.controller;b[17]=r.channel;put(b.data()+18,r.source,2);
    put(b.data()+20,r.epoch,8);
    b[28]=r.request_reason;b[29]=r.apply;b[30]=r.disable;b[31]=r.inhibit;
    put(b.data()+36,crc(b.data(),36),4); return b;
}
WireResult decode_session_reply(const std::uint8_t* b,std::size_t n,SessionReply& out) noexcept
{
    out={};
    if(!b || n!=40) return WireResult::BadLength;
    if(b[0]!=0x49 || b[1]!=0x4d || b[2]!=2 || b[3]!=2) return WireResult::BadHeader;
    if(get(b+36,4)!=crc(b,36)) return WireResult::BadChecksum;
    if(get(b+32,4)!=0) return WireResult::BadField;
    ReplyFrame v1{};
    for(std::size_t i=0;i<16;++i) v1[i]=b[i];
    v1[2]=1;put(v1.data()+20,crc(v1.data(),20),4);
    Reply r{};
    if(decode_reply(v1.data(),v1.size(),r)!=WireResult::Ok) return WireResult::BadField;
    if(r.wire==WireResult::Ok) {
        if(!b[16] || !b[17] || !get(b+18,2) || !get(b+20,8)) return WireResult::BadField;
    } else if(get(b+16,4) || get(b+20,8) ||
              b[28]!=255 || b[29]!=255 || b[30]!=255 || b[31]!=255) return WireResult::BadField;
    if((b[28]>8 && b[28]!=255) || (b[29]>5 && b[29]!=255) ||
       (b[30]>5 && b[30]!=255) || (b[31]>5 && b[31]!=255)) return WireResult::BadField;
    if(r.confirmed && (b[28]!=0 || b[29]!=0 || b[30]!=255 || b[31]!=0))
        return WireResult::BadField;
    out={r,b[16],b[17],static_cast<std::uint16_t>(get(b+18,2)),get(b+20,8),
         b[28],b[29],b[30],b[31]};
    return WireResult::Ok;
}
std::optional<SessionReplyFrame> SessionLoopback::deliver(CommandQueue& q,const DriveCommandSnapshot& local,
                                                          bool authorized,std::uint64_t now) noexcept
{
    auto frame=q.pop();
    if(!frame) { (void)system_.poll(now); return std::nullopt; }
    Command cmd{}; SessionReply reply{};
    reply.outcome.wire=decode_session(frame->data(),frame->size(),cmd);
    if(reply.outcome.wire!=WireResult::Ok) {
        (void)system_.poll(now);reply.outcome.stopped=system_.stopped();
        return encode_session_reply(reply);
    }
    auto snapshot=local; snapshot.duty=static_cast<float>(cmd.duty_permille)/1000.0F;
    const auto result=system_.submit({cmd.address,cmd.source,cmd.epoch,cmd.sequence,
        cmd.issued,snapshot,authorized && cmd.enable},now);
    reply.outcome.motor=cmd.address.motor;reply.outcome.sequence=cmd.sequence;
    reply.outcome.scheduler=result_code(result.result);reply.outcome.stopped=system_.stopped();
    reply.controller=cmd.address.controller;reply.channel=cmd.address.channel;
    reply.source=cmd.source;reply.epoch=cmd.epoch;
    if(result.supervised && result.supervised->routed && result.supervised->routed->cycle) {
        const auto& cycle=*result.supervised->routed->cycle;
        reply.outcome.confirmed=cycle.simulated_execution_confirmed;
        reply.request_reason=reason_code(cycle.decision.reason);
        reply.inhibit=inhibit_code(cycle.inhibit);
        if(cycle.apply) reply.apply=backend_code(*cycle.apply);
        if(cycle.disable) reply.disable=backend_code(*cycle.disable);
    }
    return encode_session_reply(reply);
}
} // namespace app::simulation::wire
