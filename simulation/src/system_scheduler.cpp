#include "system_scheduler.hpp"

namespace app::simulation {
SystemScheduler::Slot* SystemScheduler::find(std::uint8_t motor) noexcept
{
    for (std::size_t i=0;i<size_;++i)
        if (slots_[i].binding.address.motor == motor) return &slots_[i];
    return nullptr;
}

SchedulerResult SystemScheduler::add_motor(CommandBinding b) noexcept
{
    if (sealed_ || stopped()) return SchedulerResult::Sealed;
    if (!b.source || !b.epoch || !b.max_age ||
        !b.address.motor || !b.address.controller || !b.address.channel)
        return SchedulerResult::InvalidConfig;
    if (find(b.address.motor)) return SchedulerResult::Duplicate;
    if (size_ == slots_.size()) return SchedulerResult::Full;
    const auto result = supervisor_.add_motor(b.address);
    if (result == RegistryResult::DuplicateResource) return SchedulerResult::Duplicate;
    if (result != RegistryResult::Ok) return SchedulerResult::InvalidConfig;
    slots_[size_++].binding = b;
    return SchedulerResult::Ok;
}

SchedulerResult SystemScheduler::initialize() noexcept
{
    if (sealed_ || stopped()) return SchedulerResult::Sealed;
    sealed_ = true;
    if (!size_ || supervisor_.initialize() != RegistryResult::Ok) {
        supervisor_.stop_all();
        return SchedulerResult::NotReady;
    }
    ready_ = true;
    return SchedulerResult::Ok;
}

bool SystemScheduler::advance(std::uint64_t now) noexcept
{
    if (last_now_ && now < *last_now_) return false;
    last_now_ = now;
    return true;
}

SchedulerResult SystemScheduler::reject(SchedulerResult reason) noexcept
{
    // Conservative system-level policy once execution may have been attempted.
    if (ever_attempted_ && !stopped()) supervisor_.stop_all();
    return reason;
}

SchedulerResult SystemScheduler::poll(std::uint64_t now) noexcept
{
    if (stopped()) return SchedulerResult::Stopped;
    if (!ready_) return SchedulerResult::NotReady;
    if (!advance(now)) {
        supervisor_.stop_all();
        return SchedulerResult::InvalidTime;
    }
    for (std::size_t i=0;i<size_;++i) {
        const auto& slot = slots_[i];
        if (slot.running && slot.issued &&
            now - *slot.issued >= slot.binding.max_age) {
            supervisor_.stop_all();
            return SchedulerResult::Expired;
        }
    }
    if (supervisor_.poll(now) != SensorResult::Ok)
        return reject(SchedulerResult::PeripheralBlocked);
    return SchedulerResult::Ok;
}

SensorResult SystemScheduler::ingest(const SensorObservation& s, std::uint64_t now) noexcept
{
    if (stopped()) return SensorResult::Blocked;
    if (!ready_) return SensorResult::Missing;
    if (!advance(now)) {
        supervisor_.stop_all();
        return SensorResult::InvalidTime;
    }
    // A sensor refresh cannot hide an already-expired motor command.
    for (std::size_t i=0;i<size_;++i) {
        const auto& slot = slots_[i];
        if (slot.running && slot.issued && now - *slot.issued >= slot.binding.max_age) {
            supervisor_.stop_all();
            return SensorResult::Expired;
        }
    }
    const auto result = supervisor_.ingest(s,now);
    if (result != SensorResult::Ok) reject(SchedulerResult::PeripheralBlocked);
    return result;
}

SchedulerCycle SystemScheduler::submit(const CommandEnvelope& cmd, std::uint64_t now) noexcept
{
    SchedulerCycle out{};
    out.result = poll(now);
    if (out.result != SchedulerResult::Ok) return out;
    auto* slot = find(cmd.address.motor);
    if (!slot) { out.result = reject(SchedulerResult::UnknownMotor); return out; }
    const auto& b = slot->binding;
    if (cmd.address.controller != b.address.controller ||
        cmd.address.channel != b.address.channel || cmd.source != b.source ||
        cmd.epoch != b.epoch) {
        out.result = reject(SchedulerResult::IdentityMismatch);
        return out;
    }
    if (!cmd.sequence || (slot->sequence && cmd.sequence <= *slot->sequence) ||
        (slot->issued && cmd.issued < *slot->issued)) {
        out.result = reject(SchedulerResult::Replay);
        return out;
    }
    if (cmd.issued > now) { out.result = reject(SchedulerResult::InvalidTime); return out; }
    if (now - cmd.issued >= b.max_age) {
        out.result = reject(SchedulerResult::Expired);
        return out;
    }
    // Consume every valid envelope once, including a rejected drive command.
    slot->sequence = cmd.sequence;
    slot->issued = cmd.issued;
    if (cmd.authorized && cmd.snapshot.state == DriveState::Active)
        ever_attempted_ = true;
    out.supervised = supervisor_.route(cmd.address,cmd.snapshot,cmd.authorized,
                                       cmd.issued,now,b.max_age);
    const auto& routed = out.supervised->routed;
    if (!routed || !routed->cycle) {
        out.result = reject(SchedulerResult::ExecutionRejected);
        return out;
    }
    const auto& cycle = *routed->cycle;
    if (cycle.simulated_execution_confirmed) {
        slot->running = true;
        out.result = SchedulerResult::Ok;
    } else {
        slot->running = false;
        // A successful explicit disable is not execution confirmation.
        if (cycle.inhibit != SimulationInhibit::None ||
            cycle.disable != MOTOR_BACKEND_RESULT_OK)
            out.result = reject(SchedulerResult::ExecutionRejected);
        else out.result = SchedulerResult::ExecutionRejected;
    }
    return out;
}
} // namespace app::simulation
