# M13 six-step control target

**Build only. G1 remains HOLD.** This target compiles the portable M13
commutator and drive-state integration while retaining a disabled STM32
peripheral state. It does not replace the M9 Hall diagnostics image.

The target resets TIM1, enables its bus clock for debugger readback, and
clears `CR1`, `CCER`, `BDTR`, `AF1` and `AF2`. This leaves the counter,
channel enables, main-output enable, automatic output enable, external BREAK
and internal comparator BREAK selections clear. GPIO alternate functions,
Hall GPIO, all PWM timing registers, comparator configuration, interrupts and
DMA remain at reset. The program contains no start command, commutation table,
or recovery path.

The review records the primary board routes as `PA8/PA7` for CH1/CH1N,
`PA9/PB0` for CH2/CH2N and `PA10/PB1` for CH3/CH3N. The L6398 input truth
table treats HIN LOW and LIN HIGH as the logical all-off command. The M12
USB-only reading found LIN near ground at the Morpho contacts while the gate
drivers were unpowered. This target therefore makes no claim that clearing
TIM1 or leaving GPIO reset establishes driver-side all-off during real power
sequencing. The independent-gate-disable review in `../inverter_protection`
remains required before any powered work.

The configurable `mc::CommutationTable` exists only in portable code. Each
entry maps one of the configured six Hall codes to six logical L6398 input
levels, with separate forward and reverse arrays. No DB42S03 table is defined.
The observed Hall sequence establishes logical sensor direction and does not
establish motor phase alignment, so a table must come from measured
low-energy bench characterization after the protection gate has been cleared.

## Build

Place the complete Arm GNU Toolchain 15.2.Rel1 `bin` directory first on
`PATH`, then build in a separate directory.

```sh
arm-none-eabi-g++ --version
cmake -S firmware/target/stm32g474re/six_step_control \
  -B build/stm32g474re-m13-six-step
cmake --build build/stm32g474re-m13-six-step --parallel
arm-none-eabi-size build/stm32g474re-m13-six-step/stm32g474re_six_step_control.elf
arm-none-eabi-nm -u build/stm32g474re-m13-six-step/stm32g474re_six_step_control.elf
```

Inspect the map and disassembly for the five TIM1 disable writes only. No
flash, output activation, motor supply or motor test is part of this target.
