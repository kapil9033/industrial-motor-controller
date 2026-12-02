# M55 staged motor-control test target

This is a source/build-stage scaffold for STM32G474RE + X-NUCLEO-IHM08M1 +
Nanotec DB42S03. It is not authorized for flashing or motor-bus power. The
output gate is locked off: `M55_ENABLE_MOTOR_OUTPUT=ON` is rejected by CMake,
the target has a compile-time assertion requiring it to remain zero, runtime
prerequisites are default-deny, and the entry point never starts the drive.
Initialization and the observation loop check/read back `MOE` as clear, and
`apply()` always rejects PWM in this build. No image has been flashed and no
hardware readback was collected as part of this source-only stage.

## Timer and polarity configuration

The target selects HSI16 and APB2 `/1`; TIM1 is configured for
`PSC=0`, `ARR=799`, hence nominally `16 MHz / 800 = 20 kHz` (50 us).
The prior idle-diagnostic image had HSI16, `PSC=0`, `ARR=799` in its register
readback. This target's configuration still requires its own build/register
verification; neither readback establishes oscillator accuracy.

PA8/PA7, PA9/PB0 and PA10/PB1 are configured as TIM1 AF6 complementary
channels. HIN is active high and LIN active low. The intentional off command
is therefore HIN low / LIN high; the output-state configuration sets OSSI and
OSSR, active-low BKIN (`BKE=1`, `BKP=0`), and `AOE=0`. With the default
`M55_TIM1_DEADTIME_DTG=32`, the configured linear DTG value is 2.0 us at
16 MHz with CKD `/1`; the nominal default BDTR value is `0x1C20` with MOE
clear. This is a conservative software candidate only, not a validated
power-stage deadtime. Confirm the installed board's BKIN route and actual
driver-side levels before relying on any timer or break behavior.

## Software-only commutation preview

The DB42S03 profile table is still a candidate: its physical phase/Hall mapping
is unqualified. The target configures the software commutator and publishes
the selected candidate pattern in `motor_run_test_observation`, but does not
sample Hall GPIO or apply that pattern to the outputs. A debugger may set
`motor_run_preview_hall_state` to one of `6, 2, 3, 1, 5, 4`; set
`motor_run_preview_direction` to `0` for observed logical forward or `1` for
reverse. `preview_pattern` packs each phase into two bits (`HIN=bit 0`,
`LIN=bit 1`), with U in bits 1:0, V in 3:2, and W in 5:4. This verifies
software table selection only; it is not a powered alignment or phase-mapping
test.

`motor_run_test_observation` exposes clock and timer register readbacks,
BKIN/BIF and MOE state, initialization/configuration status, candidate Hall
state, pattern, and configured timing constants. `timer_register_mismatch_latched`
is sticky and indicates unexpected TIM1/GPIO configuration. The nominal timer
clock value is a code constant, not an independent frequency measurement.

## Required sign-offs

Do not remove the compile-time/CMake lock or enable MOE until the checklist in
[`../inverter_protection/README.md`](../inverter_protection/README.md) is
completed, evidence is recorded, and a separate test approval is given. That
includes verified Rev C BKIN routing and polarity, driver-side safe-off and
independent inhibit, calibrated current sensing and hardware trip, physical
Hall/phase mapping, timer/deadtime validation, and an approved guarded test
plan with explicit voltage/current limits and stop criteria. Low PWM duty is
not a current limit.

No flash, gate activation, PWM execution, jumper/wiring change, or motor-bus
power action is part of this source/build task.

## Build

Put the complete Arm GNU Toolchain 15.2.Rel1 `bin` directory first on `PATH`,
then build in a separate directory:

```sh
arm-none-eabi-g++ --version
cmake -S firmware/target/stm32g474re/motor_run_test \
  -B build/stm32g474re-m55-motor-run-test \
  -DM55_ENABLE_MOTOR_OUTPUT=OFF \
  -DM55_TIM1_DEADTIME_DTG=32
cmake --build build/stm32g474re-m55-motor-run-test --parallel
arm-none-eabi-size build/stm32g474re-m55-motor-run-test/stm32g474re_motor_run_test.elf
arm-none-eabi-objdump -d build/stm32g474re-m55-motor-run-test/stm32g474re_motor_run_test.elf
```

Inspect the ELF/disassembly to confirm the build has no MOE-setting path.
Building does not authorize flashing or hardware activation.
