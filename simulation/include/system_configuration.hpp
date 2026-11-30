#pragma once
#include "system_diagnostics.hpp"

namespace app::simulation {
// Immutable-after-validation configuration, host fixture only.
struct SystemConfiguration {
    StopPolicy policy{StopPolicy::Group};
    std::array<CommandBinding,MultiMotorManager::capacity> motors{};
    std::array<SensorConfig,SensorRegistry::capacity> sensors{};
    std::size_t motor_count{}, sensor_count{};
};
enum class ConfigResult { Ok, InvalidCount, InvalidPolicy, InvalidMotor,
                          DuplicateMotor, DuplicateResource, InvalidSensor,
                          DuplicateSensor, AlreadyConfigured, SetupFailed };
ConfigResult validate_configuration(const SystemConfiguration& config) noexcept;

// Owns the system and consumes configuration once. No direct backend access.
class ConfiguredSystem final {
public:
    explicit ConfiguredSystem(const SystemConfiguration& config) noexcept;
    ConfigResult result() const noexcept { return result_; }
    SensorResult ingest(const SensorObservation& sample,std::uint64_t now) noexcept;
    SchedulerCycle submit(const CommandEnvelope& command,std::uint64_t now) noexcept;
    SchedulerResult poll(std::uint64_t now) noexcept;
    StopReport stop(std::uint64_t now) noexcept;
    const EventLog& log() const noexcept { return system_.log(); }
    bool stopped() const noexcept { return system_.stopped(); }
private:
    ObservedSystem system_;
    ConfigResult result_{ConfigResult::SetupFailed};
};
}
