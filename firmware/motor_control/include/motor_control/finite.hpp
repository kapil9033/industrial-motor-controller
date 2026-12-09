#pragma once

namespace mc {

// Avoid hosted <cmath> in freestanding MCU builds.
constexpr bool is_finite(float value) noexcept
{
    constexpr float max_finite = 3.402823466e+38F;
    return value == value && value <= max_finite && value >= -max_finite;
}

} // namespace mc
