#include "managed_session.hpp"

namespace app::simulation::wire {
const LifecycleStop& ManagedSession::stop(std::uint64_t now) noexcept
{
    if(!stop_) {
        const auto count=queue_.clear();
        stop_=LifecycleStop{count,system_.stop_all(now)};
    }
    return *stop_;
}
void ManagedSession::check_client(SessionResult r,std::uint64_t now) noexcept
{
    if(r==SessionResult::Timeout || r==SessionResult::ClockInvalid ||
       r==SessionResult::Locked || client_.locked() || system_.stopped())
        stop(now);
}
SessionResult ManagedSession::poll(std::uint64_t now) noexcept
{
    if(stopped()) return SessionResult::Locked;
    const auto r=client_.poll(now);
    check_client(r,now);
    if(!stopped()) {
        (void)system_.poll(now);
        if(system_.stopped()) stop(now);
    }
    return r;
}
SensorResult ManagedSession::ingest(const SensorObservation& s,std::uint64_t now) noexcept
{
    if(stopped()) return SensorResult::Blocked;
    const auto state=client_.poll(now);
    check_client(state,now);
    if(stopped()) return SensorResult::Blocked;
    const auto r=system_.ingest(s,now);
    if(system_.stopped()) stop(now);
    return r;
}
SessionResult ManagedSession::send(const Command& c,std::uint64_t now) noexcept
{
    const auto state=poll(now);
    if(stopped()) return state==SessionResult::Timeout || state==SessionResult::ClockInvalid
        ? state : SessionResult::Locked;
    const auto r=client_.send(c,queue_,now);
    check_client(r,now);return r;
}
std::optional<SessionReplyFrame> ManagedSession::deliver(const DriveCommandSnapshot& local,
                                                          bool authorized,std::uint64_t now) noexcept
{
    (void)poll(now);
    if(stopped()) return std::nullopt;
    auto r=link_.deliver(queue_,local,authorized,now);
    if(system_.stopped()) stop(now);
    return r;
}
SessionResult ManagedSession::accept(const SessionReplyFrame& r,std::uint64_t now) noexcept
{
    const auto state=poll(now);
    if(stopped()) return state==SessionResult::Timeout || state==SessionResult::ClockInvalid
        ? state : SessionResult::Locked;
    const auto result=client_.accept(r,now);
    check_client(result,now);return result;
}
}
