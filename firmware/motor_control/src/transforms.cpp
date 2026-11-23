#include "motor_control/transforms.hpp"
#include <cmath>
namespace mc {
AlphaBeta clarke(float ia, float ib, float ic) noexcept {
    // Amplitude-invariant, zero-sequence-free Clarke transform (three measured currents).
    constexpr float one_third = 1.0f / 3.0f;
    constexpr float inv_sqrt3 = 0.5773502691896258f;
    return {(2.0f * ia - ib - ic) * one_third, (ib - ic) * inv_sqrt3};
}
DQ park(AlphaBeta ab, float a) noexcept {
    const float c = std::cos(a), s = std::sin(a);
    return {ab.alpha * c + ab.beta * s, -ab.alpha * s + ab.beta * c};
}
AlphaBeta inverse_park(DQ dq, float a) noexcept {
    const float c = std::cos(a), s = std::sin(a);
    return {dq.d * c - dq.q * s, dq.d * s + dq.q * c};
}
// TODO: Add optimized embedded implementations only after correctness reference tests.
}
