#pragma once

#include <array>
#include <cstdint>

namespace mc {

enum class HallDirection : std::uint8_t {
    Unknown,
    Forward,
    Reverse
};

enum class HallUpdate : std::uint8_t {
    Baseline,
    Unchanged,
    Transition,
    InvalidState,
    IllegalTransition
};

struct HallSnapshot {
    std::uint8_t state{0U};
    bool valid{false};
    std::uint32_t transition_count{0U};
    HallDirection direction{HallDirection::Unknown};
    std::uint32_t error_count{0U};
};

class HallDecoder final {
public:
    using Sequence = std::array<std::uint8_t, 6U>;

    explicit HallDecoder(Sequence forward_sequence) noexcept;

    HallUpdate update(std::uint8_t state) noexcept;
    void reset_baseline() noexcept;
    HallSnapshot snapshot() const noexcept;
    bool mapping_valid() const noexcept;

    static bool is_valid_state(std::uint8_t state) noexcept;
    static bool is_valid_sequence(const Sequence& sequence) noexcept;

private:
    static void increment_saturating(std::uint32_t& value) noexcept;

    Sequence sequence_;
    std::uint8_t state_{0U};
    std::uint8_t previous_state_{0U};
    std::uint32_t transition_count_{0U};
    std::uint32_t error_count_{0U};
    HallDirection direction_{HallDirection::Unknown};
    bool has_previous_state_{false};
    bool state_valid_{false};
    bool mapping_valid_{false};
};

} // namespace mc
