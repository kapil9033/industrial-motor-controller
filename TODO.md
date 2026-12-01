# Engineering backlog

## P0 — Foundation / no energized hardware
- [ ] Validate motor parameters, duty cycle, target use case and acceptance criteria (`docs/requirements.md`).
- [ ] Select and document an actual MCU development board and inverter board pinout (`hardware/README.md`).
- [ ] Implement mock HIL wiring and safety interlocks (`firmware/include/platform_interfaces.hpp`).
- [ ] Build and run host tests and refine coverage (`tests/test_control.cpp`).
- [ ] Design and review overcurrent, power-removal and regeneration strategy (`docs/safety.md`).

## P1 — Controlled motor experiments
- [ ] Add a physics-based BLDC/PMSM model and measured motor parameters (`simulation/README.md`).
- [ ] Generate real STM32 CubeMX startup/linker/BSP into a separate vendor directory (`firmware/README.md`).
- [ ] Bench-qualify the DB42S03 candidate phase/Hall table and independently verify gate inhibit before target execution.
- [ ] Complete the M55 guarded target into a real Motor RUN implementation only after independent gate-inhibit, phase alignment and protection evidence are accepted.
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
