# Phases 43–48 — Non-actuating PWM development batch

User confirmed supply output off; keep motor supply disconnected, no wiring/flash/power changes. Mac tool versions reported at 16271e6: STM32 GCC/G++ 14.3.1, CMake 4.5.1, OpenOCD 0.12.0. No scope available. G1 HOLD.

43 portable exact integer counter/divider arithmetic, rounded compare and abstract blanking ticks. 44 symbolic TIM1 review image (not actual register values; no DTG encoding, GPIO or MMIO). 45 mock execution model consumes existing request coordinator; image never grants physical output permission. 46 clears image on every cycle, sticky inhibit on timeout, fault or explicit trip. 47 regression tests synthetic snapshot and Hall decoder separately, not end-to-end physical alignment or a real Hall-to-PWM mapping. 48 existing ARM build evidence collector rebuilds unchanged non-actuating targets; manual binary review remains pending. Model is host-only, not linked to ARM targets. No activation-capable artifact or target changes. Synthetic timing values are not motor settings.

Run host verification then ARM evidence collector with known Cube toolchain PATH. Expect 25 CTest, five motion tests, four scenarios, HOST_EVIDENCE_PASS and BUILD_EVIDENCE_COLLECTED. Send full output and ARM evidence ZIP for review (contains local paths; inspect before sharing). No device connection needed.

Remaining: real DTG/polarity/channel mapping, independent inhibit, qualified electrical verification and actual phase alignment. G1 cannot be released by software tests. No flashing or powered operation.
