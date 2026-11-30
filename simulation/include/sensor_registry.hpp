#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace app::simulation {

// Normalized observations only, not raw camera images or point clouds.
// All ticks belong to a single caller-defined monotonic simulation clock.
enum class SensorKind { Camera, Lidar, Legacy };
enum class SensorUnit { Metres, Boolean };
enum class SensorResult { Ok, InvalidConfig, Duplicate, Full, Sealed, UnknownSource,
                          MetadataMismatch, InvalidValue, InvalidTime, Replay,
                          Missing, Expired, Blocked };
struct SensorConfig {
    std::uint16_t source{};
    SensorKind kind{};
    std::uint16_t frame{};
    SensorUnit unit{};
    std::uint64_t max_age{};
    float minimum_clearance_m{};
};
struct SensorObservation {
    std::uint16_t source{};
    SensorKind kind{};
    std::uint16_t frame{};
    SensorUnit unit{};
    std::uint64_t sequence{};
    std::uint64_t tick{};
    float value{};
    bool valid{};
};

class SensorRegistry final {
public:
    static constexpr std::size_t capacity = 8;
    SensorResult add(SensorConfig config) noexcept;
    SensorResult seal() noexcept;
    SensorResult ingest(const SensorObservation& sample, std::uint64_t now) noexcept;
    // All registered sources are required; empty/unsealed never permits.
    SensorResult evaluate(std::uint64_t now) noexcept;
private:
    struct Slot {
        SensorConfig config{};
        std::optional<SensorObservation> sample{};
        bool rejected{false};
    };
    bool advance(std::uint64_t now) noexcept;
    std::array<Slot,capacity> slots_{};
    std::size_t size_{};
    bool sealed_{false}, clock_invalid_{false};
    std::optional<std::uint64_t> last_now_{};
};
} // namespace app::simulation
