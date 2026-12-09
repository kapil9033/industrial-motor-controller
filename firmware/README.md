# Firmware platform — SYS-02 / SYS-06

`motor_control/` contains portable host-tested control code, including a
timestamped Hall speed estimator and a host-side tracker that joins it to the
Hall decoder. Both require caller-supplied timestamps and transitions per
mechanical revolution. The velocity controller accepts valid tracker readings;
none of this path is integrated into target firmware.
`application/` contains the drive state machine and fault manager.
`include/platform_interfaces.hpp` declares hardware interfaces.

`MotorRunExecutor` in `application/` bridges Hall-driven six-step requests to
`platform::IPwm` and exposes `poll_hardware_fault()` for a bounded periodic
runtime check. Its host tests exercise output dispatch, Hall freshness, trip
handling and output failures. No concrete STM32 PWM adapter is implemented or
enabled by the target build.

M13 adds a portable configurable six-step commutator and a drive wrapper that
is disabled by default. It has no DB42S03 phase-alignment table. The separate
`target/stm32g474re/six_step_control` build compiles the implementation while
leaving TIM1 and all GPIO output routes inactive.

**No production or motor-control MCU firmware is implemented here.** A minimal
diagnostics-only image is prepared below, but it is not cleared to flash.
Production STM32 startup, clocks, peripheral drivers and BSP remain
board-specific and must be generated/reviewed separately. Do not use host
`motor_demo` to control physical hardware.

## STM32G474RE diagnostics preparation

`target/stm32g474re/diagnostics/` contains a separate, bare-metal build target
for LED heartbeat and UART diagnostics. It does not configure motor PWM, Hall
inputs, gate-driver controls, or the portable C++ motor-control library.

The image is **build-only and not cleared to flash**: the exact stacked-board
pin mapping and hardware gate-off behavior are not verified. See
[`hardware/v0_1/firmware_pin_mapping.md`](../hardware/v0_1/firmware_pin_mapping.md)
and the board-specific warning in that target's README.

Build without connecting to or programming the target:

```sh
cmake -S firmware/target/stm32g474re/diagnostics \
  -B build/stm32g474re-diagnostics
cmake --build build/stm32g474re-diagnostics --parallel
```

## TODO
- [ ] Verify the installed IHM08M1 revision against the reviewed schematic,
      resolve board options and fault routing, and complete physical pin-map
      verification before any inverter initialization.
- [ ] Create STM32CubeMX project in `firmware/target/stm32g474/` (keep generated licenses).
- [ ] Implement independent PWM disable and gate-fault handling.
- [ ] Map ADC shunts, encoder/Hall and bus voltage with calibration.
- [ ] Measure WCET and validate high priority control ISR before energizing.
- [ ] Add nonvolatile parameters, watchdog, trace and signed update plan.
