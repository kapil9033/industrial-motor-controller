#pragma once
namespace mc {
struct AlphaBeta { float alpha; float beta; };
struct DQ { float d; float q; };
AlphaBeta clarke(float ia, float ib, float ic) noexcept;
DQ park(AlphaBeta ab, float electrical_angle_rad) noexcept;
AlphaBeta inverse_park(DQ dq, float electrical_angle_rad) noexcept;
// TODO: Add documented current-sensor conventions and motor electrical angle polarity.
// TODO: Validate execution time, numeric precision and balanced-current assumptions.
}
