#pragma once
#include "system_diagnostics.hpp"

namespace app::simulation::wire {
// Fixed-size datagrams, little endian, no native struct layout on wire.
using CommandFrame = std::array<std::uint8_t,40>;
using ReplyFrame = std::array<std::uint8_t,24>;
enum class WireResult : std::uint8_t { Ok=0, BadLength=1, BadHeader=2, BadChecksum=3, BadField=4 };
struct Command {
    MotorAddress address{};
    std::uint16_t source{};
    std::uint64_t epoch{}, sequence{}, issued{};
    bool enable{};
    std::uint16_t duty_permille{};
};
struct Reply {
    WireResult wire{WireResult::Ok};
    std::uint8_t motor{};
    std::uint64_t sequence{};
    std::uint8_t scheduler{255}; // explicit absent marker
    bool confirmed{}, stopped{};
};
std::optional<CommandFrame> encode(const Command& command) noexcept;
WireResult decode(const std::uint8_t* bytes,std::size_t length,Command& out) noexcept;
ReplyFrame encode_reply(const Reply& reply) noexcept;
WireResult decode_reply(const std::uint8_t* bytes,std::size_t length,Reply& out) noexcept;

// Test-only loopback: caller supplies a trusted local synthetic drive snapshot.
// Wire input cannot provide a phase pattern, fault state or local authorization.
class Loopback final {
public:
    explicit Loopback(ObservedSystem& system) noexcept : system_(system) {}
    ReplyFrame receive(const std::uint8_t* bytes,std::size_t length,
                       const DriveCommandSnapshot& local,bool authorized,
                       std::uint64_t now) noexcept;
private:
    ObservedSystem& system_;
};
} // namespace app::simulation::wire
