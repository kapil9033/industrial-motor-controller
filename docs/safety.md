# DOC-008 — Preliminary safety / hazard register

**STOP:** This repository contains no qualified hardware protection, motor enable sequence, STO implementation, electrical safety certification, or real gate driver code. Never connect it directly to an energized motor.

| Hazard | Example initiator | Risk reduction to engineer |
|---|---|---|
| Unexpected shaft rotation | bad boot pin state, stale command | physical guard, disabled default, explicit enable, interlock |
| High phase current | short, incorrect control gains | hardware comparator shutdown, fusing, verified current limit |
| Bus overvoltage | deceleration / regeneration | energy sink/brake path, overvoltage trip, suitable supply |
| Mechanical movement after disable | inertia / gravity | application risk assessment, mechanical brake where required |
| Overheating | prolonged torque / blocked rotor | motor and inverter thermal monitoring and derating |
| Dangerous measurement | probing switching node | properly rated isolated/differential instruments and procedure |
| Loss of communication | cable unplug, stalled task | timeout, application-specific stopping response |

## Before power stage enable
- [ ] Motor shaft and load secured with guards and an accessible power cutoff.
- [ ] Driver and MCU pinout/polarity reviewed and verified with no motor power applied.
- [ ] Independent gate shutdown and short-circuit protection bench-tested.
- [ ] DC supply current limit, fusing, bus capacitance and regen behavior verified.
- [ ] ADC offsets, sensor polarity, current scaling and plausible readings verified.
- [ ] Scope measurements reviewed by a qualified power electronics engineer.

## TODO
- [ ] Conduct HARA/FMEA and define severity, detectability and reaction times.
- [ ] Determine applicable industrial safety standards and intended use limits.
- [ ] Add tests for loss of encoder, brownout, stuck PWM, overcurrent and watchdog.
