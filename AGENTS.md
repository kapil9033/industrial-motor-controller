# Industrial motor controller

- Bench baseline: STM32G474RE on NUCLEO-G474RE (MB1367-G474RE-D01), ST X-NUCLEO-IHM08M1 inverter (MB1191-C01 Rev C, user-confirmed), and Nanotec DB42S03 BLDC. See [bench inventory](hardware/prototypes/v0_1/inventory.md) and [pin mapping](hardware/prototypes/v0_1/firmware_pin_mapping.md) for assembly details and verification gaps.
- Keep control algorithms and motor profiles in `firmware/motor_control/`, drive state and fault handling in `firmware/application/`, and hardware boundaries in `firmware/include/platform_interfaces.hpp`. Keep STM32 startup, GPIO, timers, ADC, and board wiring in `firmware/target/stm32g474re/`. See [architecture](docs/architecture.md) and [firmware layout](firmware/README.md).
- M9 is the software baseline. The DB42S03 Hall sequence `6 → 2 → 3 → 1 → 5 → 4 → 6` defines logical forward for the observed manual rotation. Mechanical CW/CCW is unassigned. The USB-only capture reported zero decoder errors in recovered frames. Sustained reverse reporting and UART delivery gaps remain open. See [Hall validation](hardware/prototypes/v0_1/hall_sensor_validation.md).
- Keep **G1 HOLD** and the Jesverty motor supply disconnected. Obtain explicit approval before applying motor power, flashing, activating gates, executing PWM, changing jumpers or wiring, committing, or pushing to GitHub. Approval for a diagnostic step does not release G1. Follow [system safety](docs/safety.md) and the [gate-driver safety checklist](hardware/prototypes/v0_1/gate_driver_safety_checklist.md).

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
