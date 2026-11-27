#include "communication/hall_telemetry.hpp"

#include <array>
#include <limits>

namespace communication {
namespace {

class TextWriter final {
public:
    TextWriter(char* destination, std::size_t capacity) noexcept
        : destination_(destination), capacity_(capacity)
    {
    }

    bool append(const char* text) noexcept
    {
        while (*text != '\0') {
            if (!append_char(*text)) {
                return false;
            }
            ++text;
        }
        return true;
    }

    bool append_char(char value) noexcept
    {
        if (length_ + 1U >= capacity_) {
            return false;
        }
        destination_[length_] = value;
        ++length_;
        destination_[length_] = '\0';
        return true;
    }

    bool append_u32(std::uint32_t value) noexcept
    {
        std::array<char, 10U> digits{};
        std::size_t count = 0U;
        do {
            digits[count] = static_cast<char>('0' + (value % 10U));
            ++count;
            value /= 10U;
        } while (value != 0U);

        while (count != 0U) {
            --count;
            if (!append_char(digits[count])) {
                return false;
            }
        }
        return true;
    }

    std::size_t length() const noexcept
    {
        return length_;
    }

private:
    char* destination_;
    std::size_t capacity_;
    std::size_t length_{0U};
};

bool append_direction(TextWriter& writer, mc::HallDirection direction) noexcept
{
    switch (direction) {
    case mc::HallDirection::Forward:
        return writer.append("forward");
    case mc::HallDirection::Reverse:
        return writer.append("reverse");
    case mc::HallDirection::Unknown:
    default:
        return writer.append("unknown");
    }
}

} // namespace

std::size_t format_hall_telemetry(
    const mc::HallSnapshot& snapshot,
    char* destination,
    std::size_t capacity) noexcept
{
    if (destination == nullptr || capacity == 0U) {
        return 0U;
    }
    destination[0] = '\0';
    TextWriter writer(destination, capacity);

    if (!writer.append("HALL H1=") ||
        !writer.append_char((snapshot.state & 1U) != 0U ? '1' : '0') ||
        !writer.append(" H2=") ||
        !writer.append_char((snapshot.state & 2U) != 0U ? '1' : '0') ||
        !writer.append(" H3=") ||
        !writer.append_char((snapshot.state & 4U) != 0U ? '1' : '0') ||
        !writer.append(" code=") ||
        !writer.append_u32(snapshot.state) ||
        !writer.append(" valid=") ||
        !writer.append_char(snapshot.valid ? '1' : '0') ||
        !writer.append(" transition_count=") ||
        !writer.append_u32(snapshot.transition_count) ||
        !writer.append(" direction=") ||
        !append_direction(writer, snapshot.direction) ||
        !writer.append(" errors=") ||
        !writer.append_u32(snapshot.error_count) ||
        !writer.append("\r\n")) {
        destination[0] = '\0';
        return 0U;
    }

    return writer.length();
}

bool HallTelemetryQueue::try_publish(const mc::HallSnapshot& snapshot) noexcept
{
    std::array<char, 128U> frame{};
    const std::size_t length =
        format_hall_telemetry(snapshot, frame.data(), frame.size());
    if (length == 0U) {
        if (dropped_frames_ != std::numeric_limits<std::uint32_t>::max()) {
            ++dropped_frames_;
        }
        return false;
    }

    const std::uint32_t head = head_.load(std::memory_order_relaxed);
    const std::uint32_t tail = tail_.load(std::memory_order_acquire);
    const std::uint32_t used =
        (head + static_cast<std::uint32_t>(capacity) - tail) %
        static_cast<std::uint32_t>(capacity);
    const std::uint32_t free =
        static_cast<std::uint32_t>(capacity - 1U) - used;
    if (length > free) {
        if (dropped_frames_ != std::numeric_limits<std::uint32_t>::max()) {
            ++dropped_frames_;
        }
        return false;
    }

    std::uint32_t next = head;
    for (std::size_t i = 0U; i < length; ++i) {
        bytes_[next] = frame[i];
        next = (next + 1U) % static_cast<std::uint32_t>(capacity);
    }
    head_.store(next, std::memory_order_release);
    return true;
}

bool HallTelemetryQueue::try_pop(char& value) noexcept
{
    const std::uint32_t tail = tail_.load(std::memory_order_relaxed);
    const std::uint32_t head = head_.load(std::memory_order_acquire);
    if (tail == head) {
        return false;
    }

    value = bytes_[tail];
    tail_.store(
        (tail + 1U) % static_cast<std::uint32_t>(capacity),
        std::memory_order_release);
    return true;
}

std::uint32_t HallTelemetryQueue::dropped_frames() const noexcept
{
    return dropped_frames_;
}

} // namespace communication
