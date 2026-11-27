#pragma once

#include "motor_control/hall_decoder.hpp"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace communication {

std::size_t format_hall_telemetry(
    const mc::HallSnapshot& snapshot,
    char* destination,
    std::size_t capacity) noexcept;

class HallTelemetryQueue final {
public:
    static constexpr std::size_t capacity = 256U;

    HallTelemetryQueue() noexcept = default;
    HallTelemetryQueue(const HallTelemetryQueue&) = delete;
    HallTelemetryQueue& operator=(const HallTelemetryQueue&) = delete;

    // Single main-loop producer; a UART transmit ISR may consume one byte at a time.
    bool try_publish(const mc::HallSnapshot& snapshot) noexcept;
    bool try_pop(char& value) noexcept;
    // Read from the producer context only, or after producer activity has stopped.
    std::uint32_t dropped_frames() const noexcept;

private:
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free,
                  "Hall telemetry requires lock-free 32-bit atomics");

    std::array<char, capacity> bytes_{};
    std::atomic<std::uint32_t> head_{0U};
    std::atomic<std::uint32_t> tail_{0U};
    std::uint32_t dropped_frames_{0U};
};

} // namespace communication
