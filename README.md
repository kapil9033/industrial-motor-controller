# Industrial Motor Controller

An **original, educational prototype** of a low-voltage BLDC motor controller, organized for a future EtherCAT/CiA 402 industrial drive. This is not a Nanotec N6 clone and has demonstrated experimental bench motion (operator reported) but is **not a qualified drive for deployment, batteries, loaded or expanded powered operation**.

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

## Current implementation
- Host-buildable pure C++ control math: Clarke/Park transforms, inverse transforms, bounded PI regulator, velocity controller.
- CLI demonstration using a synthetic motor-speed plant (not a physics-validated motor model).
- Offline CTest assertions for control mathematics and fault/state behavior.
- STM32G474RE TIM1/Hall bench target, PWM adapter, fault manager and UART runtime console; industrial protocol and commissioning interfaces remain staged.
- Requirements, safety notes, architecture, interface contract, milestone backlog.

## Quick start (macOS / Linux)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/motor_demo
python3 tools/requirements_check.py
python3 commissioning_tool/cli.py --help
```

No downloaded dependency is required for the host build. Host tests use a small local assertion harness, not GoogleTest. An external Arm GNU toolchain is required for target builds; STM32 startup, linker and target implementations are included.

## Architecture
- `SYS-01` Power stage — gate drivers, switches, current measurement (future custom hardware).
- `SYS-02` Embedded hardware — PWM, ADC, encoder and BSP interfaces.
- `SYS-03` Motor control — pure algorithms and closed-loop control.
- `SYS-04` Communication — EtherCAT ESC, CoE and CiA 402 adapters (future).
- `SYS-05` Protection — hardware trip paths and firmware fault state.
- `SYS-06` Firmware platform — boot, scheduling, parameters, diagnostics.
- `SYS-07` Commissioning — diagnostic/configuration PC interface.
- `SYS-08` Verification — tests, simulation and lab qualification.

See `docs/architecture.md` for dependencies and subsystem ownership.

## Qualification requirements before further powered commissioning
1. Perform a documented electrical hazard review and confirm motor/driver voltage and current ratings.
2. Verify emergency power removal, physical guarding, fusing, a current-limited supply and a **hardware-independent PWM disable path**.
3. Scope gate-driver inputs without power to motor phases; confirm PWM polarity, dead time, and active-low/active-high fault behavior.
4. Verify current sensing calibration and overcurrent shutdown with safe, controlled tests.
5. Obtain an appropriately qualified review of power-stage and regenerative-energy handling.

## Roadmap
See `TODO.md`. Every source file has a local `TODO` section or comments. Experimental hardware code exists; unqualified functions remain explicitly tracked.

## License
MIT for this scaffold only; verify compatibility and licensing of any added silicon SDKs and EtherCAT stacks.

## macOS: recover a disconnected debug session

Stop VS Code debugging first. Keep the motor supply disconnected.

```sh
pgrep -fl openocd
pgrep -fl arm-none-eabi-gdb
```

Only if these are leftover processes from the disconnected session and no other debug sessions are running, terminate them (these commands match all accessible processes with the exact name):

```sh
pkill -TERM -x openocd
pkill -TERM -x arm-none-eabi-gdb
```

Test OpenOCD independently of VS Code:

```sh
/opt/homebrew/bin/openocd \
-f interface/stlink.cfg \
-f target/stm32g4x.cfg \
-c "adapter speed 1000; init; halt; shutdown"
```

This connects, halts the MCU and shuts down the server without flashing or erasing. It leaves the MCU halted if successful.

| Result | Interpretation |
|---|---|
| Connection successful | Likely VS Code session-management problem |
| USB busy or access error | Possible occupied ST-Link or USB permissions issue |
| Target examination failed | Possible SWD communication problem |
| Command hangs | Possible OpenOCD or ST-Link communication issue |

Attach mode does not download a rebuilt ELF. Confirm the installed firmware and debug symbols match before interpreting observations.
