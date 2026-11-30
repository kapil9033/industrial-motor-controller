#pragma once
#include "queued_transport.hpp"

namespace app::simulation::wire {
// V2 uses unchanged V1 command payload with version byte 2 and recalculated CRC.
// Reply adds full address, source, epoch and explicit diagnostic outcomes.
using SessionReplyFrame = std::array<std::uint8_t,40>;
struct SessionReply {
    Reply outcome{};
    std::uint8_t controller{}, channel{};
    std::uint16_t source{};
    std::uint64_t epoch{};
    std::uint8_t request_reason{255}, apply{255}, disable{255}, inhibit{255};
};
std::optional<CommandFrame> encode_session(const Command& c) noexcept;
WireResult decode_session(const std::uint8_t* b,std::size_t n,Command& out) noexcept;
SessionReplyFrame encode_session_reply(const SessionReply& r) noexcept;
WireResult decode_session_reply(const std::uint8_t* b,std::size_t n,SessionReply& out) noexcept;

enum class SessionResult { Ok, Busy, InvalidCommand, QueueFull, NoPending,
                           InvalidReply, Uncorrelated, RemoteRejected, Timeout,
                           ClockInvalid, Locked, Waiting };
class SessionClient final {
public:
    // Timeout locks this client permanently; a new session requires external review.
    SessionClient(Command binding,std::uint64_t timeout) noexcept
        : binding_(binding), timeout_(timeout) {}
    SessionResult send(const Command& c,CommandQueue& q,std::uint64_t now) noexcept;
    SessionResult poll(std::uint64_t now) noexcept;
    SessionResult accept(const SessionReplyFrame& frame,std::uint64_t now) noexcept;
    bool locked() const noexcept { return locked_; }
    const std::optional<SessionReply>& last_reply() const noexcept { return last_; }
private:
    bool advance(std::uint64_t now) noexcept;
    Command binding_{};
    std::uint64_t timeout_{}, sent_{}, last_sequence_{};
    std::optional<std::uint64_t> last_now_{};
    std::optional<Command> pending_{};
    std::optional<SessionReply> last_{};
    bool locked_{false};
};
class SessionLoopback final {
public:
    explicit SessionLoopback(ObservedSystem& s) noexcept : system_(s) {}
    // Only host fixture calls this. No implicit retries or cached authorization.
    std::optional<SessionReplyFrame> deliver(CommandQueue& q,const DriveCommandSnapshot& local,
                                             bool authorized,std::uint64_t now) noexcept;
private:
    ObservedSystem& system_;
};
}
