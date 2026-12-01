# M55 guarded motor-run test target

**Build only. G1 remains HOLD.**

This target is the fail-closed firmware entry point for future Motor RUN
testing. It does not contain a motor commutation table and does not initialize
Hall GPIO, PWM GPIO, TIM1 channel outputs, ADCs, comparators or DMA.

The entry point continuously writes TIM1 `CR1`, `CCER`, `BDTR`, `AF1` and
`AF2` to zero, and keeps `SixStepDrive` disabled. The build is rejected if
`M55_ENABLE_MOTOR_OUTPUT=ON` is used.

`motor_run_test_observation` exposes readback for static or debugger review.
`motor_output_enabled` and `commutation_configured` are immutable zero values
in source and must remain zero. This image is not a Motor RUN implementation
and provides no evidence that it is safe to energize the inverter.

The application now includes `MotorRunGate`, a default-deny prerequisite gate
for commutation, Hall mapping, independent gate inhibit, BREAK, ADC, overcurrent,
bus voltage, guarding and operator authorization. `SixStepDrive::start()` does
not accept an activation request until this gate is explicitly armed. `disable()`
and `disarm_motor_run()` revoke it.

## Build

Put the complete Arm GNU Toolchain 15.2.Rel1 `bin` directory first on `PATH`,
then build in a separate directory:

```sh
arm-none-eabi-g++ --version
cmake -S firmware/target/stm32g474re/motor_run_test \
  -B build/stm32g474re-m55-motor-run-test \
  -DM55_ENABLE_MOTOR_OUTPUT=OFF
cmake --build build/stm32g474re-m55-motor-run-test --parallel
arm-none-eabi-size build/stm32g474re-m55-motor-run-test/stm32g474re_motor_run_test.elf
arm-none-eabi-nm -u build/stm32g474re-m55-motor-run-test/stm32g474re_motor_run_test.elf
```

Do not flash or execute this target. A measured Hall-to-phase table,
independent hardware gate inhibit, timer and BREAK review, ADC calibration,
watchdog and separately approved flash/run procedure are required before a
real motor-run firmware can be created.
