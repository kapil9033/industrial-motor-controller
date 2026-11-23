# Industrial Motor Controller

An **original, educational prototype** of a low-voltage BLDC motor controller, organized for a future EtherCAT/CiA 402 industrial drive. This is not a Nanotec N6 clone and is **not ready to energize a motor, connect batteries, or deploy on machinery**.

## Current implementation
- Host-buildable pure C++ control math: Clarke/Park transforms, inverse transforms, bounded PI regulator, velocity controller.
- CLI demonstration using a synthetic motor-speed plant (not a physics-validated motor model).
- Offline CTest assertions for control mathematics and fault/state behavior.
- Interfaces and safe-disabled placeholders for MCU hardware, inverter, fault manager, protocol and commissioning tool.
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

No downloaded dependency is required for the host build. Host tests use a small local assertion harness, not GoogleTest. An STM32 toolchain, CubeMX-generated BSP and target-specific implementations are **not included**.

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

## Rules before first energized test
1. Perform a documented electrical hazard review and confirm motor/driver voltage and current ratings.
2. Verify emergency power removal, physical guarding, fusing, a current-limited supply and a **hardware-independent PWM disable path**.
3. Scope gate-driver inputs without power to motor phases; confirm PWM polarity, dead time, and active-low/active-high fault behavior.
4. Verify current sensing calibration and overcurrent shutdown with safe, controlled tests.
5. Obtain an appropriately qualified review of power-stage and regenerative-energy handling.

## Roadmap
See `TODO.md`. Every source file has a local `TODO` section or comments. All unresolved hardware-specific logic is deliberately left unimplemented.

## License
MIT for this scaffold only; verify compatibility and licensing of any added silicon SDKs and EtherCAT stacks.
