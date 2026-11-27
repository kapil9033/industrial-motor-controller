# STM32G474RE diagnostics image

This standalone bare-metal target is separate from the portable C++ motor
control library. It configures only the candidate Nucleo LED (PA5) and USART2
TX (PA2). It does not configure Hall inputs, gate-driver controls, timers,
motor PWM outputs, ADCs, or inverter faults.

The candidate PA5/PA2 assignments come from the earlier blink-test source.
The hardware inventory records that test as occurring before the inverter was
stacked. Neither pin assignment has been verified against the exact Nucleo
revision and X-NUCLEO-IHM08M1 schematic together. See
`hardware/prototypes/v0_1/firmware_pin_mapping.md`.

The Hall GPIO adapter is built as a separate object target for compile
validation only. It is not linked into this ELF or called by `main`; its
PA15/PB3/PB10 setup must remain inactive until the installed-board routing,
Hall circuit population/power sequencing, actual MCU-pad voltages, and
debug-pin configuration are verified. STM32G474RE datasheet DS12288 Rev 6
classifies PA15 as FT_f, PB3 as FT, and PB10 as TT_a; PB10 is not 5 V tolerant.
Portable Hall decoding and bounded telemetry are host-tested and their C++17
translation units now cross-compile with Arm GNU Toolchain 15.2.Rel1, but are
not linked into this diagnostic ELF. The telemetry queue is not connected to
this image's USART2 transmitter. See
`hardware/prototypes/v0_1/hall_sensor_validation.md`.

The separate C++ link/runtime integration smoke build lives in
`firmware/target/stm32g474re/hall_integration/`. It does not replace or modify
this diagnostic image and is not approved to flash.

**Build-only status: NOT CLEARED TO FLASH OR ENERGIZE.** This image does not
assert a verified gate-disable signal and cannot prove that the inverter is
disabled on reset, debugger halt, or firmware failure. It is not authorization
to connect external motor power. Do not flash until the unresolved pin mapping
and G1 checks in the hardware safety checklist are independently verified.

Build without touching the target:

```sh
cmake -S firmware/target/stm32g474re/diagnostics \
  -B build/stm32g474re-diagnostics
cmake --build build/stm32g474re-diagnostics --parallel
```

UART settings are 115200 baud, 8-N-1, assuming the reset-default 16 MHz HSI
clock. This image does not change the system clock.
