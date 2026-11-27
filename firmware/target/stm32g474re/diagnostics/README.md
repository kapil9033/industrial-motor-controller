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
