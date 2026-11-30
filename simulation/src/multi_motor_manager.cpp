#include "multi_motor_manager.hpp"

namespace app::simulation {
MultiMotorManager::Slot* MultiMotorManager::find(std::uint8_t motor) noexcept
{
    for (auto& slot : slots_)
        if (slot.coordinator && slot.address.motor == motor) return &slot;
    return nullptr;
}
const MultiMotorManager::Slot* MultiMotorManager::find(std::uint8_t motor) const noexcept
{
    for (const auto& slot : slots_)
        if (slot.coordinator && slot.address.motor == motor) return &slot;
    return nullptr;
}

RegistryResult MultiMotorManager::add(MotorAddress address) noexcept
{
    if (sealed_ || stopped_) return RegistryResult::Sealed;
    if (address.motor == 0 || address.controller == 0 || address.channel == 0)
        return RegistryResult::InvalidAddress;
    if (find(address.motor)) return RegistryResult::DuplicateMotor;
    for (const auto& slot : slots_)
        if (slot.coordinator && slot.address.controller == address.controller &&
            slot.address.channel == address.channel) return RegistryResult::DuplicateResource;
    if (size_ == capacity) return RegistryResult::Full;
    auto& slot = slots_[size_];
    slot.address = address;
    slot.coordinator.emplace(address.motor,address.controller);
    ++size_;
    return RegistryResult::Ok;
}

RegistryResult MultiMotorManager::initialize_all() noexcept
{
    if (sealed_ || stopped_) return RegistryResult::Sealed;
    if (policy_ != StopPolicy::Independent && policy_ != StopPolicy::Group)
        return RegistryResult::InvalidPolicy;
    if (size_ == 0) return RegistryResult::NotReady;
    sealed_ = true;
    for (auto& slot : slots_) {
        if (slot.coordinator && slot.coordinator->initialize() != MOTOR_BACKEND_RESULT_OK) {
            stop_all();
            return RegistryResult::InitFailed;
        }
    }
    ready_ = true;
    return RegistryResult::Ok;
}

RegistryResult MultiMotorManager::set_responses(std::uint8_t motor, MockResponses responses) noexcept
{
    auto* slot = find(motor);
    if (!slot) return RegistryResult::NotFound;
    slot->coordinator->set_responses(responses);
    return RegistryResult::Ok;
}

RoutedCycle MultiMotorManager::route(MotorAddress address, const DriveCommandSnapshot& command,
                                    bool authorized, std::uint64_t issued_tick,
                                    std::uint64_t now_tick, std::uint64_t max_age) noexcept
{
    RoutedCycle result{};
    if (stopped_) { result.routing = RegistryResult::Stopped; return result; }
    if (!ready_) return result;
    auto* slot = find(address.motor);
    if (!slot) { result.routing = RegistryResult::NotFound; return result; }
    if (slot->address.controller != address.controller ||
        slot->address.channel != address.channel) {
        result.routing = RegistryResult::InvalidAddress;
        return result;
    }
    result.routing = RegistryResult::Ok;
    result.cycle = slot->coordinator->timed_cycle(command, authorized, issued_tick, now_tick, max_age);
    if (policy_ == StopPolicy::Group && result.cycle->inhibit != SimulationInhibit::None) {
        stop_all();
        result.group_stopped = true;
    }
    return result;
}

StopReport MultiMotorManager::stop_all() noexcept
{
    stopped_ = true;
    sealed_ = true;
    ready_ = false;
    StopReport report{};
    for (std::size_t i = 0; i < size_; ++i) {
        report.results[i] = slots_[i].coordinator->trip(SimulationInhibit::ExternalTrip);
        ++report.attempted;
    }
    last_stop_ = report;
    return report;
}

std::optional<motor_backend_context_t> MultiMotorManager::observation(std::uint8_t motor) const noexcept
{
    const auto* slot = find(motor);
    if (!slot) return std::nullopt;
    return slot->coordinator->observation();
}
} // namespace app::simulation
