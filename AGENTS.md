# Industrial motor controller

- Bench baseline: STM32G474RE on NUCLEO-G474RE (MB1367-G474RE-D01), ST X-NUCLEO-IHM08M1 inverter (MB1191-C01 Rev C, user-confirmed), and Nanotec DB42S03 BLDC. See [bench inventory](hardware/v0_1/inventory.md) and [pin mapping](hardware/v0_1/firmware_pin_mapping.md) for assembly details and verification gaps.
- Keep control algorithms and motor profiles in `firmware/motor_control/`, drive state and fault handling in `firmware/application/`, and hardware boundaries in `firmware/include/platform_interfaces.hpp`. Keep STM32 startup, GPIO, timers, ADC, and board wiring in `firmware/target/stm32g474re/`. See [architecture](docs/architecture.md) and [firmware layout](firmware/README.md).
- M9 is the software baseline. The DB42S03 Hall sequence `6 → 2 → 3 → 1 → 5 → 4 → 6` defines logical forward for the observed manual rotation. Mechanical CW/CCW is unassigned. The USB-only capture reported zero decoder errors in recovered frames. Sustained reverse reporting and UART delivery gaps remain open. See [Hall validation](hardware/v0_1/hall_sensor_validation.md).
- Current bench branch: B1–B3 functional milestones operator-reported complete; B4 current feedback/protection is next. Read PROJECT_CONTEXT.md current status and the motor_run_test README before planning. G1 remains an open hardware qualification gate, not a blanket software development HOLD. Historical no-motion statements are not current status.
- Default to output-disabled builds and disconnected motor power for development, inspection and debugging. The experimental bench image has reported motion but waives unverified prerequisites; it is not qualified for expanded powered operation. Obtain explicit approval and appropriate verified safeguards before physical tests, flashing, wiring changes or power application. Do not equate UART START, duty ceiling or successful rotation with safety release. Follow [system safety](docs/safety.md) and [gate-driver checklist](hardware/v0_1/gate_driver_safety_checklist.md). Obtain authorization before committing or pushing; documentation update requests authorize their scoped repository edits.

## Firmware readability convention

- Use descriptive named constants for memory-mapped register addresses, offsets, masks and timing values where practical. Add concise comments naming the peripheral/register/bit, what the operation does and why it is needed. Include units and clock assumptions for conversions or delays; cite the relevant reference manual/datasheet section when known. Distinguish nominal assumptions from measured values.
- Apply this convention to every new or changed low-level firmware block, including ADC, PWM, GPIO, UART, timer and Cortex-M debug registers. Do not silently change behavior while making readability-only edits.

- Define hardware-output build switches in the owning target CMakeLists.txt only. Source files may read the build macro, but must not supply a fallback definition. Fail compilation if a required output switch is missing. Do not equate a compile-time switch with hardware qualification.

## Build and test

Run host checks from the repository root:

```sh
cmake --preset host-debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python3 -m unittest discover -s tests -p test_motion_model.py
```

For target builds, put the complete **Arm GNU Toolchain 15.2.Rel1** `bin` directory first on `PATH`. Use the release with target headers and runtime libraries, and verify `arm-none-eabi-g++ --version`. The default diagnostics build is Hall-OFF:

```sh
cmake -S firmware/target/stm32g474re/hall_diagnostics \
  -B build/stm32g474re-hall-diagnostics-off -DM8_ENABLE_HALL_GPIO=OFF
cmake --build build/stm32g474re-hall-diagnostics-off --parallel
```

Use a separate build directory for the Hall-ON variant. See the [target README](firmware/target/stm32g474re/hall_diagnostics/README.md) for the variant, ELF checks, and approval requirements.
