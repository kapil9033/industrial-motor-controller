#pragma once
#include "session_transport.hpp"

namespace app::simulation::wire {
// Owns queue, client and observed system: no external queue or dispatch bypass.
// Conservative simulation policy: session failure stops all registered motors.
// One fixed command binding per instance; additional motors may be registered
// for group-stop testing, but only the bound motor receives commands here.
struct LifecycleStop {
    std::size_t cancelled{};
    StopReport report{};
};
class ManagedSession final {
public:
    ManagedSession(Command binding,std::uint64_t timeout) noexcept
        : client_(binding,timeout),link_(system_) {}
    ManagedSession(const ManagedSession&)=delete;
    ManagedSession& operator=(const ManagedSession&)=delete;
    SensorResult add_sensor(SensorConfig c) noexcept { return system_.add_sensor(c); }
    SchedulerResult add_motor(CommandBinding b) noexcept { return system_.add_motor(b); }
    SchedulerResult initialize() noexcept { return system_.initialize(); }
    SensorResult ingest(const SensorObservation& s,std::uint64_t now) noexcept;
    SessionResult send(const Command& c,std::uint64_t now) noexcept;
    SessionResult poll(std::uint64_t now) noexcept;
    std::optional<SessionReplyFrame> deliver(const DriveCommandSnapshot& local,
                                             bool authorized,std::uint64_t now) noexcept;
    SessionResult accept(const SessionReplyFrame& r,std::uint64_t now) noexcept;
    const LifecycleStop& stop(std::uint64_t now) noexcept;
    bool stopped() const noexcept { return stop_.has_value(); }
    std::size_t queued() const noexcept { return queue_.size(); }
    const EventLog& log() const noexcept { return system_.log(); }
private:
    void check_client(SessionResult r,std::uint64_t now) noexcept;
    ObservedSystem system_{StopPolicy::Group};
    CommandQueue queue_{};
    SessionClient client_;
    SessionLoopback link_;
    std::optional<LifecycleStop> stop_{};
};
}
