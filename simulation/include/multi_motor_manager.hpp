#pragma once
#include "mock_motor_coordinator.hpp"
#include <array>
#include <cstddef>

namespace app::simulation {

struct MotorAddress {
    std::uint8_t motor{};
    std::uint8_t controller{};
    std::uint8_t channel{};
};
enum class StopPolicy { Independent, Group };
enum class RegistryResult { Ok, InvalidAddress, DuplicateMotor, DuplicateResource,
                            Full, Sealed, NotFound, NotReady, Stopped, InitFailed, InvalidPolicy };

struct RoutedCycle {
    RegistryResult routing{RegistryResult::NotReady};
    std::optional<CycleResult> cycle{};
    bool group_stopped{false};
};

struct StopReport {
    std::array<std::optional<motor_backend_result_t>, 8> results{};
    std::size_t attempted{};
};

// Fixed capacity host simulation. No external backend injection.
// Serialized calls only; registry owns all coordinator lifetimes.
class MultiMotorManager final {
public:
    static constexpr std::size_t capacity = 8;
    explicit MultiMotorManager(StopPolicy policy) noexcept : policy_(policy) {}
    MultiMotorManager(const MultiMotorManager&) = delete;
    MultiMotorManager& operator=(const MultiMotorManager&) = delete;
    MultiMotorManager(MultiMotorManager&&) = delete;
    MultiMotorManager& operator=(MultiMotorManager&&) = delete;

    RegistryResult add(MotorAddress address) noexcept;
    RegistryResult initialize_all() noexcept;
    RegistryResult set_responses(std::uint8_t motor, MockResponses responses) noexcept;
    RoutedCycle route(MotorAddress address, const DriveCommandSnapshot& command,
                      bool authorized, std::uint64_t issued_tick,
                      std::uint64_t now_tick, std::uint64_t max_age) noexcept;
    StopReport stop_all() noexcept;
    std::optional<motor_backend_context_t> observation(std::uint8_t motor) const noexcept;
    std::size_t size() const noexcept { return size_; }
    bool stopped() const noexcept { return stopped_; }
    const StopReport& last_stop() const noexcept { return last_stop_; }
private:
    struct Slot {
        MotorAddress address{};
        std::optional<MockMotorCoordinator> coordinator{};
    };
    Slot* find(std::uint8_t motor) noexcept;
    const Slot* find(std::uint8_t motor) const noexcept;
    std::array<Slot, capacity> slots_{};
    std::size_t size_{};
    StopPolicy policy_;
    bool sealed_{false}, ready_{false}, stopped_{false};
    StopReport last_stop_{};
};

} // namespace app::simulation
