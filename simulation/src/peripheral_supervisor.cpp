#include "peripheral_supervisor.hpp"

namespace app::simulation {
RegistryResult PeripheralSupervisor::initialize() noexcept
{
    if (initialized_ || motors_.stopped()) return RegistryResult::Sealed;
    if (sensors_.seal() != SensorResult::Ok) return RegistryResult::NotReady;
    initialized_ = true;
    return motors_.initialize_all();
}
void PeripheralSupervisor::stop_on_rejection(SensorResult result) noexcept
{
    // Before first authorized route, missing data prevents startup without a trip.
    // After any permitted execution attempt, loss of a required input latches all-stop.
    if (armed_ && result != SensorResult::Ok && !motors_.stopped())
        motors_.stop_all();
}
SensorResult PeripheralSupervisor::ingest(const SensorObservation& s, std::uint64_t now) noexcept
{
    const auto result = sensors_.ingest(s,now);
    stop_on_rejection(result);
    if (result == SensorResult::Ok && armed_) stop_on_rejection(sensors_.evaluate(now));
    return result;
}
SensorResult PeripheralSupervisor::poll(std::uint64_t now) noexcept
{
    const auto result = sensors_.evaluate(now);
    stop_on_rejection(result);
    return result;
}
SupervisedCycle PeripheralSupervisor::route(MotorAddress a, const DriveCommandSnapshot& s,
                                           bool authorized, std::uint64_t issued,
                                           std::uint64_t now, std::uint64_t max_age) noexcept
{
    SupervisedCycle result{};
    const bool was_stopped = motors_.stopped();
    result.sensors = poll(now);
    if (!was_stopped && motors_.stopped()) result.stop = motors_.last_stop();
    if (result.sensors != SensorResult::Ok || motors_.stopped()) return result;
    result.routed = motors_.route(a,s,authorized,issued,now,max_age);
    if (result.routed->cycle && result.routed->cycle->simulated_execution_confirmed)
        armed_ = true;
    if (result.routed->group_stopped) result.stop = motors_.last_stop();
    return result;
}
} // namespace app::simulation
