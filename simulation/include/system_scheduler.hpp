#pragma once
#include "peripheral_supervisor.hpp"

namespace app::simulation {

struct CommandBinding {
    MotorAddress address{};
    std::uint16_t source{};
    std::uint64_t epoch{};
    std::uint64_t max_age{};
};
struct CommandEnvelope {
    MotorAddress address{};
    std::uint16_t source{};
    std::uint64_t epoch{};
    std::uint64_t sequence{};
    std::uint64_t issued{};
    DriveCommandSnapshot snapshot{};
    bool authorized{false};
};
enum class SchedulerResult { Ok, InvalidConfig, Duplicate, Full, Sealed, NotReady,
                             Stopped, UnknownMotor, IdentityMismatch, Replay,
                             InvalidTime, Expired, PeripheralBlocked, ExecutionRejected };
struct SchedulerCycle {
    SchedulerResult result{SchedulerResult::NotReady};
    std::optional<SupervisedCycle> supervised{};
};

// Deterministic host test harness. No actual clock, thread or transport.
// Single owner; all calls must be serialized. Source IDs are not credentials.
class SystemScheduler final {
public:
    explicit SystemScheduler(StopPolicy policy) noexcept : supervisor_(policy) {}
    SensorResult add_sensor(SensorConfig c) noexcept { return supervisor_.add_sensor(c); }
    SchedulerResult add_motor(CommandBinding b) noexcept;
    SchedulerResult initialize() noexcept;
    SensorResult ingest(const SensorObservation& sample, std::uint64_t now) noexcept;
    SchedulerResult poll(std::uint64_t now) noexcept;
    SchedulerCycle submit(const CommandEnvelope& command, std::uint64_t now) noexcept;
    StopReport stop_all() noexcept { return supervisor_.stop_all(); }
    bool stopped() const noexcept { return supervisor_.stopped(); }
    const StopReport& last_stop() const noexcept { return supervisor_.last_stop(); }
    std::optional<motor_backend_context_t> observation(std::uint8_t id) const noexcept {
        return supervisor_.observation(id);
    }
private:
    struct Slot {
        CommandBinding binding{};
        std::optional<std::uint64_t> sequence{};
        std::optional<std::uint64_t> issued{};
        bool running{false};
    };
    Slot* find(std::uint8_t motor) noexcept;
    bool advance(std::uint64_t now) noexcept;
    SchedulerResult reject(SchedulerResult reason) noexcept;
    PeripheralSupervisor supervisor_;
    std::array<Slot,MultiMotorManager::capacity> slots_{};
    std::size_t size_{};
    bool sealed_{false}, ready_{false}, ever_attempted_{false};
    std::optional<std::uint64_t> last_now_{};
};

} // namespace app::simulation
