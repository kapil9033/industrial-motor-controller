#pragma once
// Bench-only runtime settings for the motor_run_test image, entered over the UART.
// Pure logic: no hardware access, no allocation, host-testable.
//
// Lines (exact, uppercase, single spaces; terminated by CR and/or LF):
//   CONFIG                 print the current settings
//   DEFAULTS               restore the settings the image booted with
//   SET MODE RUN           Hall-commutated run (default)
//   SET MODE SWEEP         open-loop sweep of all six patterns (Hall only reported)
//   SET MODE HOLDn         hold pattern n (0..5) open loop, for meter/scope probing
//   SET DIR FWD|REV        commutation direction (REV = forward table, high/low swapped)
//   SET DUTY n             PWM duty in percent, 1..<build-time ceiling>
//   SET RUNMS n            automatic stop after n ms (100..60000)
//   SET STALEMS n          stop and latch a fault after n ms without a Hall edge (50..5000)
//   SET STEPMS n           sweep/hold step time in ms (50..5000)
// START, STOP and STATUS stay with the normal command parser.
#include <cstddef>
#include <cstdint>

namespace target {

enum class BenchMode : std::uint8_t { Run, Sweep, Hold };

struct BenchSettings {
    BenchMode mode{BenchMode::Run};
    std::uint8_t hold_index{0U}; // Used when mode == Hold (0..5).
    bool reverse{false};
    std::uint32_t duty_percent{5U};
    std::uint32_t max_run_ms{5000U};
    std::uint32_t stale_ms{500U};
    std::uint32_t step_ms{300U};
};

enum class BenchLineResult : std::uint8_t {
    None,     // Line not complete yet, or an empty line.
    NotBench, // Complete line that is not a bench command: the normal parser handles it.
    Config,   // CONFIG
    Changed,  // A setting was accepted.
    Defaults, // DEFAULTS applied.
    Busy,     // A bench command arrived while the motor was active; nothing changed.
    Rejected  // Unknown key, bad value, or out of range; nothing changed.
};

class BenchConsole final {
public:
    BenchConsole(const BenchSettings& defaults, std::uint32_t max_duty_percent) noexcept
        : defaults_{defaults}, settings_{defaults}, max_duty_percent_{max_duty_percent} {}

    const BenchSettings& settings() const noexcept { return settings_; }
    std::uint32_t max_duty_percent() const noexcept { return max_duty_percent_; }

    // Feed one received character. 'busy' must be true while the motor is being driven.
    BenchLineResult feed(char c, bool busy) noexcept {
        if (c == '\r' || c == '\n') {
            const bool had_data = size_ > 0U || invalid_;
            BenchLineResult result = BenchLineResult::None;
            if (had_data) {
                result = (invalid_ || size_ == 0U) ? BenchLineResult::NotBench
                                                   : handle(size_, busy);
            }
            size_ = 0U; // Reset only after the line has been handled (handle() reads it).
            invalid_ = false;
            return result;
        }
        if (invalid_) { return BenchLineResult::None; }
        if (c < 0x20 || c > 0x7E || size_ == sizeof(buffer_)) {
            invalid_ = true;
            return BenchLineResult::None;
        }
        buffer_[size_++] = c;
        return BenchLineResult::None;
    }

    void discard_line() noexcept { size_ = 0U; invalid_ = true; }

private:
    bool equals(const char* word) const noexcept {
        std::size_t i = 0U;
        while (i < size_ && word[i] != '\0' && word[i] == buffer_[i]) { ++i; }
        return i == size_ && word[i] == '\0';
    }
    bool value_is(std::size_t start, const char* word) const noexcept {
        std::size_t i = 0U;
        while (start + i < size_ && word[i] != '\0' && word[i] == buffer_[start + i]) { ++i; }
        return start + i == size_ && word[i] == '\0';
    }
    bool starts_with(const char* word) const noexcept {
        std::size_t i = 0U;
        while (word[i] != '\0') {
            if (i >= size_ || buffer_[i] != word[i]) { return false; }
            ++i;
        }
        return true;
    }
    // Parses 1..5 decimal digits from 'start' to the end of the line.
    bool number(std::size_t start, std::uint32_t& out) const noexcept {
        if (start >= size_ || size_ - start > 5U) { return false; }
        std::uint32_t value = 0U;
        for (std::size_t i = start; i < size_; ++i) {
            if (buffer_[i] < '0' || buffer_[i] > '9') { return false; }
            value = value * 10U + static_cast<std::uint32_t>(buffer_[i] - '0');
        }
        out = value;
        return true;
    }
    static bool in_range(std::uint32_t v, std::uint32_t lo, std::uint32_t hi) noexcept {
        return v >= lo && v <= hi;
    }

    BenchLineResult handle(std::size_t, bool busy) noexcept {
        if (equals("CONFIG")) { return BenchLineResult::Config; }
        if (equals("DEFAULTS")) {
            if (busy) { return BenchLineResult::Busy; }
            settings_ = defaults_;
            return BenchLineResult::Defaults;
        }
        if (!starts_with("SET ")) { return BenchLineResult::NotBench; }
        if (busy) { return BenchLineResult::Busy; }

        BenchSettings next = settings_;
        std::uint32_t value = 0U;
        if (starts_with("SET MODE ")) {
            constexpr std::size_t kStart = 9U;
            if (value_is(kStart, "RUN")) {
                next.mode = BenchMode::Run;
            } else if (value_is(kStart, "SWEEP")) {
                next.mode = BenchMode::Sweep;
            } else if (size_ == kStart + 5U && starts_with("SET MODE HOLD") &&
                       buffer_[kStart + 4U] >= '0' && buffer_[kStart + 4U] <= '5') {
                next.mode = BenchMode::Hold;
                next.hold_index = static_cast<std::uint8_t>(buffer_[kStart + 4U] - '0');
            } else {
                return BenchLineResult::Rejected;
            }
        } else if (starts_with("SET DIR ")) {
            if (value_is(8U, "FWD")) { next.reverse = false; }
            else if (value_is(8U, "REV")) { next.reverse = true; }
            else { return BenchLineResult::Rejected; }
        } else if (starts_with("SET DUTY ")) {
            if (!number(9U, value) || !in_range(value, 1U, max_duty_percent_)) {
                return BenchLineResult::Rejected;
            }
            next.duty_percent = value;
        } else if (starts_with("SET RUNMS ")) {
            if (!number(10U, value) || !in_range(value, 100U, 60000U)) {
                return BenchLineResult::Rejected;
            }
            next.max_run_ms = value;
        } else if (starts_with("SET STALEMS ")) {
            if (!number(12U, value) || !in_range(value, 50U, 5000U)) {
                return BenchLineResult::Rejected;
            }
            next.stale_ms = value;
        } else if (starts_with("SET STEPMS ")) {
            if (!number(11U, value) || !in_range(value, 50U, 5000U)) {
                return BenchLineResult::Rejected;
            }
            next.step_ms = value;
        } else {
            return BenchLineResult::Rejected;
        }
        settings_ = next;
        return BenchLineResult::Changed;
    }

    BenchSettings defaults_;
    BenchSettings settings_;
    std::uint32_t max_duty_percent_;
    char buffer_[32]{};
    std::size_t size_{0U};
    bool invalid_{false};
};

} // namespace target
