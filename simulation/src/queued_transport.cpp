#include "queued_transport.hpp"
namespace app::simulation::wire {
ClientResult DiagnosticClient::send(const Command& c,CommandQueue& q) noexcept
{
    if(pending_) return ClientResult::Busy;
    const auto frame=encode(c);
    if(!frame) return ClientResult::InvalidCommand;
    if(!q.push(*frame)) return ClientResult::QueueFull;
    pending_=c; last_.reset(); return ClientResult::Ok;
}
ClientResult DiagnosticClient::accept(const ReplyFrame& frame) noexcept
{
    if(!pending_) return ClientResult::NoPending;
    Reply reply{};
    if(decode_reply(frame.data(),frame.size(),reply)!=WireResult::Ok)
        return ClientResult::InvalidReply;
    // Unidentified malformed-frame responses cannot prove correlation.
    if(reply.wire!=WireResult::Ok || reply.motor!=pending_->address.motor ||
       reply.sequence!=pending_->sequence) return ClientResult::Uncorrelated;
    last_=reply;
    const bool success=reply.scheduler==0 && reply.confirmed && !reply.stopped && pending_->enable;
    pending_.reset();
    return success?ClientResult::Ok:ClientResult::RemoteRejected;
}
}
