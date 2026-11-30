#include "session_transport.hpp"
namespace app::simulation::wire {
bool SessionClient::advance(std::uint64_t now) noexcept
{
    if(last_now_ && now<*last_now_) { locked_=true;pending_.reset();last_.reset();return false; }
    last_now_=now; return true;
}
SessionResult SessionClient::poll(std::uint64_t now) noexcept
{
    if(locked_) return SessionResult::Locked;
    if(!advance(now)) return SessionResult::ClockInvalid;
    if(!pending_) return SessionResult::NoPending;
    if(now-sent_>=timeout_) {
        locked_=true;pending_.reset();last_.reset();return SessionResult::Timeout;
    }
    return SessionResult::Waiting;
}
SessionResult SessionClient::send(const Command& c,CommandQueue& q,std::uint64_t now) noexcept
{
    const auto state=poll(now);
    if(state==SessionResult::Waiting) return SessionResult::Busy;
    if(state!=SessionResult::NoPending) return state;
    if(!timeout_ || c.address.motor!=binding_.address.motor ||
       c.address.controller!=binding_.address.controller || c.address.channel!=binding_.address.channel ||
       c.source!=binding_.source || c.epoch!=binding_.epoch ||
       c.sequence<=last_sequence_ || c.issued>now) return SessionResult::InvalidCommand;
    auto frame=encode_session(c);
    if(!frame) return SessionResult::InvalidCommand;
    if(!q.push(*frame)) return SessionResult::QueueFull;
    pending_=c;sent_=now;last_sequence_=c.sequence;last_.reset();
    return SessionResult::Ok;
}
SessionResult SessionClient::accept(const SessionReplyFrame& frame,std::uint64_t now) noexcept
{
    const auto state=poll(now);
    if(state!=SessionResult::Waiting) return state;
    SessionReply r{};
    if(decode_session_reply(frame.data(),frame.size(),r)!=WireResult::Ok) return SessionResult::InvalidReply;
    const auto& c=*pending_;
    if(r.outcome.wire!=WireResult::Ok || r.outcome.motor!=c.address.motor ||
       r.controller!=c.address.controller || r.channel!=c.address.channel ||
       r.source!=c.source || r.epoch!=c.epoch || r.outcome.sequence!=c.sequence)
        return SessionResult::Uncorrelated;
    const bool success=c.enable && r.outcome.confirmed && !r.outcome.stopped && r.outcome.scheduler==0;
    pending_.reset();last_=r;
    if(r.outcome.stopped) locked_=true;
    return success?SessionResult::Ok:SessionResult::RemoteRejected;
}
}
