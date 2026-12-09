#pragma once

namespace mc {

// Avoid hosted <cmath> in freestanding MCU builds.
constexpr bool is_finite(float value) noexcept
{
    constexpr float max_finite = 3.402823466e+38F;
    return value == value && value <= max_finite && value >= -max_finite;
}

// Float magnitude without hosted math headers. Non-finite values are
// preserved for the existing validation paths.
constexpr float magnitude(float value) noexcept
{
    return value < 0.0F ? -value : (value == 0.0F ? 0.0F : value);
}

} // namespace mc
