#pragma once
#include "system_configuration.hpp"
#include "session_transport.hpp"

namespace app::simulation {
// Target-independent datagram boundary for offline adapters. No actual IO.
// The trusted local context must come from the caller at delivery time.
struct LocalCommandContext {
    DriveCommandSnapshot snapshot{};
    bool authorized{false};
};
enum class AdapterResult { Accepted, Malformed, NotReady, Rejected };
struct AdapterOutcome {
    AdapterResult result{AdapterResult::NotReady};
    wire::WireResult wire_result{wire::WireResult::Ok};
    std::optional<SchedulerCycle> cycle{};
};
class DatagramAdapter final {
public:
    explicit DatagramAdapter(ConfiguredSystem& system) noexcept : system_(system) {}
    AdapterOutcome receive(const std::uint8_t* bytes,std::size_t count,
                           const LocalCommandContext& local,std::uint64_t now) noexcept;
private:
    ConfiguredSystem& system_;
};
}
