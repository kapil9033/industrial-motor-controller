# Engineering backlog

## Current bench status — 2026-12-16

Source reviewed: bench/motor-run-first-spin at b811486699918a29a6d49d819f293ef1ebe74692. B1 first rotation and B2/B3 completion are operator-reported; source implementation inspected. Fresh host/target logs and bidirectional measurement records were not supplied for this review.

- B1: Hall-commutated first spin reported (15% configured duty, 5000 ms run limit, 1000 ms stale-Hall limit).
- B2: direction selection via `SET DIR FWD|REV`; bench reverse table uses forward[(i+3)%6], leaving the legacy profile reverse table unchanged. Physical CW/CCW labels are not assigned.
- B3: runtime RAM settings via BenchConsole, CONFIG, DEFAULTS, SET MODE RUN/SWEEP/HOLDn, SET DUTY, SET RUNMS, SET STALEMS, SET STEPMS; settings latched at START, changes rejected while driving. Boot defaults restored on reset. Duty ceiling enforced by parser and adapter. RPM magnitude telemetry is available; not a calibrated speed loop. Parser tests exist and are registered; fresh execution not independently verified.
- Current scope: functional experimental bench prototype, NOT a qualified drive. G1 is an open hardware qualification gate, not a blocker on offline development or a denial of already reported motor motion. Default diagnostic image remains output-disabled. No new physical test authorization is implied by documentation or a START command.
- B4 next: qualified single-shunt current feedback (R44 / candidate PC1 route), sampling window, calibration and protection evidence; independent inhibit, overcurrent trip threshold/response, bus/regen, reset/halt/watchdog and guarding remain open. No higher duty, longer run, reversal under motion or loaded operation is authorized by this milestone record.
- B2/B3 residual regression work: duplicate START currently reconfigures and restarts the run timer; busy check is not standstill confirmation; invalid command during sweep does not clear sweep_active; sweep/hold use step counts rather than RUNMS and bypass executor active-state tracking. current_feedback_qualified currently reflects waived sensors_ready in output builds, not calibration. Correct these and add host lifecycle tests before expanding powered scope.
- B5: current/speed closed-loop integration after B4; B6: qualified continuous operation; B7: multi-motor integration.

Authoritative current status: [PROJECT_CONTEXT.md](PROJECT_CONTEXT.md); actual target commands: [motor_run_test README](firmware/target/stm32g474re/motor_run_test/README.md). Historical phase prompts and HOLD statements describe their original evidence scope; do not restart completed work or interpret them as current project-wide development prohibitions. The qualification register remains unchanged until actual evidence is accepted.

## B4 acceptance queue
- [ ] Correct misleading readiness telemetry and duplicate START / sweep lifecycle issues; add regression tests.
- [ ] Establish actual single-shunt route, calibration and valid synchronized acquisition window.
- [ ] Verify independent shutdown, overcurrent protection, bus limits and watchdog response with reviewed evidence.
- [ ] Record measured current and valid RPM evidence before closing B4.
- [ ] Keep PI tuning and extended powered tests gated by qualification.


## Legacy P0 — Foundation (historical backlog; reconcile against current source)
- [ ] Validate motor parameters, duty cycle, target use case and acceptance criteria (`docs/requirements.md`).
- [ ] Select and document an actual MCU development board and inverter board pinout (`hardware/README.md`).
- [ ] Implement mock HIL wiring and safety interlocks (`firmware/include/platform_interfaces.hpp`).
- [ ] Build and run host tests and refine coverage (`tests/test_control.cpp`).
- [ ] Design and review overcurrent, power-removal and regeneration strategy (`docs/safety.md`).

## Legacy P1 — Controlled motor experiments (remaining qualification items)
- [ ] Add a physics-based BLDC/PMSM model and measured motor parameters (`simulation/README.md`).
- [ ] Generate real STM32 CubeMX startup/linker/BSP into a separate vendor directory (`firmware/README.md`).
- [ ] Bench-qualify the DB42S03 candidate phase/Hall table and independently verify gate inhibit before target execution.
- [x] Experimental M55 Hall RUN implementation (B1–B3 operator-reported complete).
- [ ] Qualify M55 protection and phase alignment before expanded powered operation.
- [ ] Implement PWM and ADC synchronized capture on target; gate all outputs behind independent safety checks.
- [ ] Tune current loop with hardware-aware saturation, fault response and oscillation monitoring.
- [ ] Add encoder and Hall feedback; validate direction, offsets and plausibility.

## P2 — Industrial operation
- [ ] Add EtherCAT SubDevice Controller driver and licensed stack (`firmware/communication/README.md`).
- [ ] Map CiA 402 states and object dictionary, distributed clocks, PDO/SDO and timeouts.
- [ ] Define an authenticated binary commissioning/telemetry protocol (`commissioning_tool/README.md`).
- [ ] Plan EMC, environmental, security and EtherCAT conformance qualification.

## P3 — Commercialization
- [ ] Industrial PCB, DFM/DFT, thermal design, protection, manufacturing tests.
- [ ] Security update, vulnerability handling and SBOM processes.
- [ ] Independent hazard review and applicable standards/regulatory assessment.
