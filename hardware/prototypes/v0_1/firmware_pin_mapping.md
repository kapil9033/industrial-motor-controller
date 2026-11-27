# Firmware V0.2 pin mapping and verification status

**Status: HOLD — mappings are not verified for the stacked boards.**

This document separates source-code candidates from physical verification.
The repository does not contain the exact NUCLEO-G474RE schematic, the
X-NUCLEO-IHM08M1 schematic, or an STM32CubeMX `.ioc`/generated pin
configuration. The connection photographs and planning diagram do not prove
connector orientation, signal continuity, logic levels, or reset behavior.
No signal below should be treated as approved for an energized inverter.

## Target identification

OpenOCD detected a Cortex-M4 r0p1 and read STM32 DBGMCU IDCODE `0x20036469`
over ST-LINK on 2026-11-27. The device ID field is `0x469`, consistent with
the STM32G474 family. The project is configured for STM32G474RE. The physical
board is recorded as NUCLEO-G474RE MB1367-G474RE-D01 based on its marking;
the exact MCU package marking has not been separately photographed. The
X-NUCLEO-IHM08M1 PCB revision remains unverified.

## Signal table

| Function / connector | Candidate MCU signal | Evidence | Verification status / restriction |
|---|---|---|---|
| Nucleo user LED LD2 | PA5 | Used by the earlier standalone blink-test source | **Unverified with IHM08M1 stacked.** Earlier test was reported before stacking. Diagnostics image only drives this candidate pin. |
| ST-LINK virtual COM TX | USART2_TX, PA2, AF7 | Used by earlier blink-test source; UART output configured there | **Unverified with IHM08M1 stacked.** 115200 baud depends on reset-default 16 MHz HSI. Diagnostics image only drives this candidate pin. |
| ST-LINK virtual COM RX | USART2_RX, candidate PA3, AF7 | No target code or repository pin configuration | **Unverified and unused.** |
| IHM08M1 J1 | DC input `+VIN` and `GND` | Hardware connection notes and board labels | **No MCU pin.** Actual polarity/continuity and supply state remain open; no external supply is authorized. |
| IHM08M1 J16 | `OUT1`, `OUT2`, `OUT3` motor phases | Hardware connection notes; motor wire colors are reported only | **No MCU pin.** Phase identity/continuity is unverified. |
| IHM08M1 J3 Hall interface | Hall supply, sensor GND, H1, H2, H3 | Functional signals listed in wiring notes | **MCU GPIO mapping, connector orientation, motor harness order, logic voltage, and pull-up requirements are unverified. No Hall GPIOs are configured.** |
| IHM08M1 gate-driver enable / shutdown | Unknown | No board schematic, CubeMX config, or measured pin mapping in the repository | **Unverified. No enable or disable pin is configured. The firmware cannot guarantee gate-off.** |
| IHM08M1 PWM inputs | Unknown timer/channel and MCU pins | No board schematic or STM32 configuration file | **Unverified. No timer or motor PWM output is configured.** |
| IHM08M1 fault output(s) | Unknown | Safety checklist requests measurement; no pin mapping provided | **Unverified and unused.** |
| IHM08M1 current-sense / bus-voltage ADC | Unknown | No schematic or ADC configuration | **Unverified and unused.** |

## Firmware boundary

`firmware/target/stm32g474re/diagnostics/` is target-specific and does not
link the portable C++ motor-control library. It only configures the candidate
PA5 LED and PA2 UART TX identified above. It does not configure Hall inputs,
gate-driver controls, motor PWM, ADC, or fault inputs.

Because gate-off behavior through reset, debugger halt, and firmware failure
has not been verified, this image is build-only and **not cleared to flash**.
The firmware cannot satisfy the G1 checklist's explicit gate-off verification
until the correct hardware signals and safe reset states are established.

## Open verification items

- Record the MCU package marking and X-NUCLEO-IHM08M1 PCB revision.
- Obtain/review the exact Nucleo and IHM08M1 schematics, including shield
  header routing and signal voltage domains.
- Verify whether PA5 and PA2 are unused by the stacked IHM08M1 assembly.
- Identify and verify the gate-driver disable path and its reset-default
  polarity; test behavior on reset, debugger halt, and firmware failure.
- Identify PWM timer pins, fault outputs, current-sense ADCs, and bus-voltage
  sensing from the exact board revision; keep all motor PWM disabled.
- Verify J3 pin 1 orientation, motor Hall wire order, Hall supply voltage,
  output levels, and pull-ups before defining Hall GPIOs.
- Complete the unpowered G0 checks and the G1 logic-only checks in
  `safety_checklist.md`. Record measurements; do not infer checklist passes
  from photographs.
- Verify jumper identities and positions, especially J9, before any future
  power connection. This software work did not inspect or change jumpers.

## Diagnostics image test record — 2026-11-27

- Target identified by OpenOCD as STM32G47/G48xx, IDCODE `0x20036469`;
  ST-LINK V3 reported target voltage approximately 3.285 V.
- Built `stm32g474re_diagnostics.elf` (ARM ELF, 1,636 bytes text, no undefined
  symbols) using the local GNU Arm toolchain.
- With user approval, programmed the image using OpenOCD. Flash verification
  reported `Verified OK`; target was reset afterward.
- UART on `/dev/cu.usbmodem112403` at 115200 baud produced repeated
  `Heartbeat #` messages (observed counts #12 through #37). The startup banner
  was not captured because serial monitoring began after the image had
  started.
- ST-LINK reads of GPIOA ODR returned both `0x00000000` and `0x00000020` in
  successive samples, consistent with PA5 toggling. The LED was not visually
  inspected, and the PA5-to-LD2 mapping remains unverified for the stacked
  board.
- No motor PWM, Hall input, or gate-driver control was configured by the
  image. Jumper positions were not changed. The Jesverty supply was to remain
  disconnected; no motor power was applied as part of this firmware test.
- This test does **not** establish gate-driver-off behavior on reset, debugger
  halt, or firmware failure. G1 remains **HOLD** pending gate-disable mapping
  and independent verification, board schematics, and completion of the
  hardware checks above.
