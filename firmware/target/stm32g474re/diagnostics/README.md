# STM32G474RE USB-only diagnostic firmware V0.2

This is a minimal bare-metal target for **NUCLEO-G474RE MB1367-G474RE-D01** with the X-NUCLEO-IHM08M1 shield stacked. It is separate from the portable C++ motor-control library.

**Scope:** PA5 is configured as a candidate LED output; PA2 as USART2_TX AF7. No Hall GPIO, ADC, motor timer/PWM, or gate-driver enable/disable pin is configured. See [pin mapping and hardware test log](../../../../hardware/prototypes/v0_1/firmware_pin_mapping.md) for the evidence level of these assignments.

## Actual hardware test (2026-11-27)

With explicit operator approval, a diagnostic ELF was flashed using OpenOCD. The programmer reported `Verified OK`, reset succeeded, and the target was running. UART output at 115200 baud repeatedly displayed `Heartbeat #` (observed counts 12–37); the boot banner was not captured because monitoring started late. GPIOA ODR bit 5 toggled in SWD samples; the physical LED and pin-to-LED mapping were not visually verified. The Jesverty motor supply was disconnected. These observations are recorded in the pin-mapping document.

**Disposition: USB-only diagnostics observed; G1 is still HOLD.** Successful programming and UART output do not establish motor-drive disable during reset, debugger halt, watchdog failure, or software faults. Do **not** connect the Jesverty supply to J1 or attempt motor movement based on this result.

## Build (host machine, no hardware interaction)

```sh
cmake -S firmware/target/stm32g474re/diagnostics -B build/stm32g474re-diagnostics
cmake --build build/stm32g474re-diagnostics --parallel
```

The existing code uses reset-default 16 MHz HSI and USART2 baud-rate register value 139 for approximately 115200 baud. It is a diagnostic example, **not a general-purpose STM32 hardware abstraction layer or safe power-stage firmware**.

## Remaining tasks (do not assume schematics are validated)

- [ ] Resolve the exact STM32 pin routes with D01 Nucleo and IHM08M1 schematics, including signal conflicts on PA5/PA2.
- [ ] Determine the L6398 gate-driver input, shutdown and fault paths, physical pull states and power-domain behavior.
- [ ] Verify shutdown at reset, debugger halt, broken firmware and loss of USB, using appropriate instruments; no motor power during initial review.
- [ ] Confirm J9 OPEN, all J1/J3/J16 connections, USB power jumpers and Hall voltage domain by direct inspection/measurement.
- [ ] Record the operator's measurements in the hardware gate log; keep G1 on HOLD until accepted.
- [ ] Only after safety review, introduce read-only Hall diagnostics behind a verified pin assignment and voltage-domain boundary.

See [Codex task V0.3](../../../../hardware/prototypes/v0_1/CODEX_NEXT_TASK.md) for a concrete read-only source inspection and change plan.
