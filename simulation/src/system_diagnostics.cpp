#include "system_diagnostics.hpp"

namespace app::simulation {
void EventLog::append(const DiagnosticEvent& event) noexcept
{
    if (size_ == capacity) { ++dropped_; return; }
    events_[size_++] = event;
}
const DiagnosticEvent* EventLog::at(std::size_t index) const noexcept
{
    return index < size_ ? &events_[index] : nullptr;
}
namespace {
template<class T> void field(std::ostream& out,const std::optional<T>& v)
{
    if (v) out << static_cast<int>(*v);
}
}
void EventLog::write_csv(std::ostream& out) const
{
    out << "kind,tick,source,motor,sequence,scheduler,sensor,request_reason,apply,disable,confirmed,stopped,stop_attempted";
    for (std::size_t i=0;i<MultiMotorManager::capacity;++i) out << ",stop_slot_" << i;
    out << ",schema_version,event_index,dropped_total,pre_status,post_status,inhibit\n";
    for (std::size_t i=0;i<size_;++i) {
        const auto& e=events_[i];
        out << static_cast<int>(e.kind) << ',' << e.tick << ',' << e.source << ','
            << static_cast<unsigned>(e.motor) << ',' << e.sequence << ',';
        field(out,e.scheduler); out << ','; field(out,e.sensor); out << ',';
        field(out,e.request_reason); out << ','; field(out,e.apply); out << ',';
        field(out,e.disable);
        out << ',' << static_cast<int>(e.confirmed) << ',' << static_cast<int>(e.stopped) << ',';
        if(e.stop) out << e.stop->attempted;
        for(std::size_t j=0;j<MultiMotorManager::capacity;++j) {
            out << ','; if(e.stop) field(out,e.stop->results[j]);
        }
        out << ",2," << i << ',' << dropped_ << ',';
        field(out,e.pre_status); out << ','; field(out,e.post_status); out << ',';
        field(out,e.inhibit); out << '\n';
    }
}
void ObservedSystem::record(DiagnosticEvent e,bool was_stopped) noexcept
{
    e.stopped=scheduler_.stopped();
    if (!was_stopped && e.stopped) e.stop=scheduler_.last_stop();
    log_.append(e);
}
SchedulerResult ObservedSystem::initialize() noexcept
{
    const bool before=stopped();
    const auto r=scheduler_.initialize();
    DiagnosticEvent e{}; e.kind=EventKind::Initialize; e.scheduler=r;
    record(e,before); return r;
}
SensorResult ObservedSystem::ingest(const SensorObservation& s,std::uint64_t now) noexcept
{
    const bool before=stopped();
    const auto r=scheduler_.ingest(s,now);
    DiagnosticEvent e{}; e.kind=EventKind::Sensor; e.tick=now; e.source=s.source;
    e.sequence=s.sequence; e.sensor=r; record(e,before); return r;
}
SchedulerResult ObservedSystem::poll(std::uint64_t now) noexcept
{
    const bool before=stopped();
    const auto r=scheduler_.poll(now);
    DiagnosticEvent e{}; e.kind=EventKind::Poll; e.tick=now; e.scheduler=r;
    record(e,before); return r;
}
SchedulerCycle ObservedSystem::submit(const CommandEnvelope& cmd,std::uint64_t now) noexcept
{
    const bool before=stopped();
    auto r=scheduler_.submit(cmd,now);
    DiagnosticEvent e{}; e.kind=EventKind::Command; e.tick=now; e.source=cmd.source;
    e.motor=cmd.address.motor; e.sequence=cmd.sequence; e.scheduler=r.result;
    if(r.supervised) {
        e.sensor=r.supervised->sensors;
        if(r.supervised->routed && r.supervised->routed->cycle) {
            const auto& cycle=*r.supervised->routed->cycle;
            e.request_reason=cycle.decision.reason; e.apply=cycle.apply;
            e.disable=cycle.disable; e.confirmed=cycle.simulated_execution_confirmed;
            e.pre_status=cycle.pre_status; e.post_status=cycle.post_status; e.inhibit=cycle.inhibit;
        }
    }
    record(e,before); return r;
}
StopReport ObservedSystem::stop_all(std::uint64_t now) noexcept
{
    const bool before=stopped();
    const auto report=before ? scheduler_.last_stop() : scheduler_.stop_all();
    DiagnosticEvent e{}; e.kind=EventKind::ExplicitStop; e.tick=now;
    e.scheduler=SchedulerResult::Stopped;
    record(e,before);
    return report;
}
} // namespace app::simulation
