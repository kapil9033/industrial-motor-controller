#pragma once
#include "wire_protocol.hpp"

namespace app::simulation::wire {
// Serialized, bounded FIFO; no threads, device access or automatic retries.
class CommandQueue final {
public:
    static constexpr std::size_t capacity=8;
    bool push(const CommandFrame& frame) noexcept {
        if(size_==capacity) return false;
        frames_[(head_+size_)%capacity]=frame; ++size_; return true;
    }
    std::optional<CommandFrame> pop() noexcept {
        if(!size_) return std::nullopt;
        auto frame=frames_[head_]; head_=(head_+1)%capacity; --size_; return frame;
    }
    std::size_t clear() noexcept { const auto n=size_; head_=0; size_=0; return n; }
    std::size_t size() const noexcept { return size_; }
private:
    std::array<CommandFrame,capacity> frames_{};
    std::size_t head_{},size_{};
};

enum class ClientResult { Ok, Busy, InvalidCommand, QueueFull, NoPending,
                          InvalidReply, Uncorrelated, RemoteRejected };
class DiagnosticClient final {
public:
    ClientResult send(const Command& command,CommandQueue& queue) noexcept;
    ClientResult accept(const ReplyFrame& frame) noexcept;
    bool pending() const noexcept { return pending_.has_value(); }
    const std::optional<Reply>& last_reply() const noexcept { return last_; }
private:
    std::optional<Command> pending_{};
    std::optional<Reply> last_{};
};

// Local execution context is supplied at delivery, not stored in the queue.
class QueuedLoopback final {
public:
    explicit QueuedLoopback(ObservedSystem& system) noexcept : system_(system),link_(system) {}
    std::optional<ReplyFrame> deliver(CommandQueue& queue,const DriveCommandSnapshot& local,
                                      bool authorized,std::uint64_t now) noexcept {
        const auto frame=queue.pop();
        if(!frame) { (void)system_.poll(now); return std::nullopt; }
        return link_.receive(frame->data(),frame->size(),local,authorized,now);
    }
private:
    ObservedSystem& system_;
    Loopback link_;
};
}
