#pragma once

#include "motor_control/hall_decoder.hpp"

namespace mc::profiles {

struct DB42S03HallProfile final {
    // Nanotec DB42S03 drawing rev 4, 2014-10-24, page 1.
    // Manufacturer nominal data, not qualified operating limits.
    static constexpr unsigned poles=8U;
    static constexpr unsigned pole_pairs=poles/2U;
    static constexpr unsigned hall_impulses_per_rev=24U;
    static constexpr float rated_voltage_v=24.0F;
    static constexpr float rated_current_a=1.79F;
    static constexpr float peak_current_a=5.4F;
    static constexpr float rated_speed_rpm=4000.0F;
    static constexpr float rated_power_w=26.0F;
    static constexpr float line_resistance_ohm=1.5F;
    static constexpr float line_inductance_mh=2.1F;
    static constexpr bool delta_winding=true;
    // Documentary table available; installed phase/Hall correspondence unqualified.
    static constexpr bool manufacturer_commutation_documented=true;
    static constexpr bool physical_mapping_qualified=false;

    // Historical observed sequence, not a mechanical direction convention.
    static constexpr HallDecoder::Sequence observed_sequence{
        6U, 2U, 3U, 1U, 5U, 4U
    };
};

} // namespace mc::profiles
