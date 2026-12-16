# DOC-008 — Preliminary safety / hazard register

**Current status (2026-12-16):** Experimental B1–B3 bench operation is operator-reported and real gate-driver/TIM1 code exists. It is not a qualified hardware protection system, STO implementation or certified drive. G1 hardware qualification remains open; no new powered scope is authorized. Offline development and output-disabled diagnostics may continue. See [current project status](../PROJECT_CONTEXT.md).

| Hazard | Example initiator | Risk reduction to engineer |
|---|---|---|
| Unexpected shaft rotation | bad boot pin state, stale command | physical guard, disabled default, explicit enable, interlock |
| High phase current | short, incorrect control gains | hardware comparator shutdown, fusing, verified current limit |
| Bus overvoltage | deceleration / regeneration | energy sink/brake path, overvoltage trip, suitable supply |
| Mechanical movement after disable | inertia / gravity | application risk assessment, mechanical brake where required |
| Overheating | prolonged torque / blocked rotor | motor and inverter thermal monitoring and derating |
| Dangerous measurement | probing switching node | properly rated isolated/differential instruments and procedure |
| Loss of communication | cable unplug, stalled task | timeout, application-specific stopping response |

## Open qualification requirements for further powered commissioning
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
