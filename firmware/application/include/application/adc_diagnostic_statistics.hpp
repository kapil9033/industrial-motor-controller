#pragma once
#include "application/feedback_loop.hpp"
#include <cstdint>
namespace app {
// Bounded raw-code statistics, not calibrated current or a protection input.
struct AdcDiagnosticStatistics {
    std::uint32_t count{0};
    std::array<std::uint16_t,3> minimum{}, maximum{};
    std::uint32_t max_frame_interval_us{0};
    std::uint64_t last_timestamp_us{0};
    bool timing_invalid{false};
    void add(const RawCurrentFrame& raw) noexcept {
        if (!raw.valid || timing_invalid) return;
        if (count != 0 && raw.timestamp_us <= last_timestamp_us) {
            timing_invalid=true; return;
        }
        if (count != 0) {
            const auto dt=raw.timestamp_us-last_timestamp_us;
            const auto bounded=dt>UINT32_MAX?UINT32_MAX:static_cast<std::uint32_t>(dt);
            if (bounded>max_frame_interval_us) max_frame_interval_us=bounded;
        }
        for (unsigned i=0;i<3;++i) {
            if (count==0 || raw.code[i]<minimum[i]) minimum[i]=raw.code[i];
            if (count==0 || raw.code[i]>maximum[i]) maximum[i]=raw.code[i];
        }
        last_timestamp_us=raw.timestamp_us;
        if (count!=UINT32_MAX) ++count;
    }
};
}
