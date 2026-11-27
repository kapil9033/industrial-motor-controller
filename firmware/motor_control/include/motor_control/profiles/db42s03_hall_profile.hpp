#pragma once

#include "motor_control/hall_decoder.hpp"

namespace mc::profiles {

struct DB42S03HallProfile final {
    static constexpr HallDecoder::Sequence observed_sequence{
        6U, 2U, 3U, 1U, 5U, 4U
    };
};

} // namespace mc::profiles
