#pragma once
#include <cstdint>

namespace app {
// Fixed-size, scalar, idle-only acquisition evidence. CPU timestamps mark
// register reads, not the ADC aperture or a qualified PWM measurement window.
struct IdleAdcBurst {
    static constexpr std::uint32_t target_count=1024U;
    static constexpr std::uint32_t nominal_interval_cycles=800U;
    // Broad diagnostic screening band, not a control deadline or trip limit.
    static constexpr std::uint32_t min_interval_cycles=400U;
    static constexpr std::uint32_t max_interval_cycles=1200U;
    std::uint32_t count{0}, sum{0}, minimum{0}, maximum{0};
    std::uint32_t min_interval{0}, max_interval{0}, interval_errors{0};
    std::uint32_t last_cycle{0};
    bool invalid_code{false};

    bool add(std::uint32_t code, std::uint32_t cycle) noexcept {
        if (count>=target_count || invalid_code) return false;
        if (code>4095U) { invalid_code=true; return false; }
        if (count==0) { minimum=maximum=code; }
        else {
            // Unsigned delta handles a single CYCCNT rollover.
            const auto dt=static_cast<std::uint32_t>(cycle-last_cycle);
            if (count==1 || dt<min_interval) min_interval=dt;
            if (dt>max_interval) max_interval=dt;
            if (dt<min_interval_cycles || dt>max_interval_cycles) ++interval_errors;
            if (code<minimum) minimum=code;
            if (code>maximum) maximum=code;
        }
        last_cycle=cycle; sum+=code; ++count; return true;
    }
    bool complete() const noexcept {
        return count==target_count && interval_errors==0 && !invalid_code;
    }
    // Rounded mean of raw ADC codes only; not a calibration coefficient.
    std::uint32_t mean_code() const noexcept {
        return count==0?0U:(sum+count/2U)/count;
    }
};
}
