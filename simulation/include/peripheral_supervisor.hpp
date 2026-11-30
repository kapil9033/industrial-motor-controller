#pragma once
#include "sensor_registry.hpp"
#include "multi_motor_manager.hpp"

namespace app::simulation {
struct SupervisedCycle {
    SensorResult sensors{SensorResult::Missing};
    std::optional<RoutedCycle> routed{};
    std::optional<StopReport> stop{};
};

// Owns registry and manager, so no direct mutable manager bypass.
// All required peripheral inputs are permissive only: never generate a motor command.
class PeripheralSupervisor final {
public:
    explicit PeripheralSupervisor(StopPolicy policy) noexcept : motors_(policy) {}
    SensorResult add_sensor(SensorConfig c) noexcept { return sensors_.add(c); }
    RegistryResult add_motor(MotorAddress a) noexcept { return motors_.add(a); }
    RegistryResult initialize() noexcept;
    SensorResult ingest(const SensorObservation& s, std::uint64_t now) noexcept;
    SensorResult poll(std::uint64_t now) noexcept;
    SupervisedCycle route(MotorAddress a, const DriveCommandSnapshot& s,
                          bool authorized, std::uint64_t issued, std::uint64_t now,
                          std::uint64_t max_age) noexcept;
    StopReport stop_all() noexcept { return motors_.stop_all(); }
    bool stopped() const noexcept { return motors_.stopped(); }
    const StopReport& last_stop() const noexcept { return motors_.last_stop(); }
    std::optional<motor_backend_context_t> observation(std::uint8_t id) const noexcept {
        return motors_.observation(id);
    }
private:
    void stop_on_rejection(SensorResult result) noexcept;
    SensorRegistry sensors_{};
    MultiMotorManager motors_;
    bool initialized_{false}, armed_{false};
};
} // namespace app::simulation
