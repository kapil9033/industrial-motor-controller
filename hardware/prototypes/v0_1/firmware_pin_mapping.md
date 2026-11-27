# Firmware V0.2 pin mapping and verification status

**Status: HOLD — inverter control and protection mappings are not verified.**
Status terms: **VERIFIED** means supported by inspected official revision
documents or direct test evidence; **CANDIDATE** means a source or user report
suggests an assignment but it is not verified for the assembled board;
**UNRESOLVED** means evidence is insufficient to identify the signal safely.

This document separates source-code candidates from physical verification.
The user identifies the installed X-NUCLEO-IHM08M1 as MB1191-C01, Rev C, and
reports that this is the current production revision. This revision
identification is user-reported; the matching schematic and official revision
documentation have not yet been reviewed. The repository does not contain
the exact NUCLEO-G474RE schematic, the IHM08M1 Rev C schematic, or an
STM32CubeMX `.ioc`/generated pin configuration. The connection photographs
and planning diagram do not prove connector orientation, signal continuity,
logic levels, or reset behavior. The official ST PDF links are recorded in
`references.md`, but could not be retrieved from this environment during this
review. No signal below should be treated as approved for an energized
inverter.

## Target identification

OpenOCD detected a Cortex-M4 r0p1 and read STM32 DBGMCU IDCODE `0x20036469`
over ST-LINK on 2026-11-27. The device ID field is `0x469`, consistent with
the STM32G474 family. The project is configured for STM32G474RE. The physical
board is recorded as NUCLEO-G474RE MB1367-G474RE-D01 based on its marking;
the exact MCU package marking has not been separately photographed. The
IHM08M1 revision is user-reported as MB1191-C01 / Rev C (current production),
but its schematic/net mapping is not verified.

## Signal mapping inventory

“Unknown” means no reliable source was available in this checkout; it is not
permission to infer the signal from a similar Nucleo, an example project, a
connector shape, or a software package configuration. Connector references
below distinguish board-level connectors from Nucleo morpho/header pins.

| Function | STM32 GPIO / AF / peripheral | Nucleo header pin | IHM08M1 connector pin / net | Active polarity / reset state | Evidence | Classification |
|---|---|---|---|---|---|---|
| Phase U high-side PWM | Unknown | Unknown | Unknown | Unknown | IHM08M1 Rev C identified by user; official schematic unavailable | **UNRESOLVED; not configured** |
| Phase U low-side PWM | Unknown | Unknown | Unknown | Unknown | IHM08M1 Rev C identified by user; official schematic unavailable | **UNRESOLVED; not configured** |
| Phase V high-side PWM | Unknown | Unknown | Unknown | Unknown | IHM08M1 Rev C identified by user; official schematic unavailable | **UNRESOLVED; not configured** |
| Phase V low-side PWM | Unknown | Unknown | Unknown | Unknown | IHM08M1 Rev C identified by user; official schematic unavailable | **UNRESOLVED; not configured** |
| Phase W high-side PWM | Unknown | Unknown | Unknown | Unknown | IHM08M1 Rev C identified by user; official schematic unavailable | **UNRESOLVED; not configured** |
| Phase W low-side PWM | Unknown | Unknown | Unknown | Unknown | IHM08M1 Rev C identified by user; official schematic unavailable | **UNRESOLVED; not configured** |
| Gate-driver enable / shutdown | Unknown | Unknown | Unknown | Unknown; external bias and gate-driver default unknown | Rev C reported by user; matching schematic and measured reset behavior unavailable | **UNRESOLVED; no independent disable path established** |
| Driver fault output | Unknown | Unknown | Unknown | Polarity and asserted state unknown | Safety checklist calls for identification; no schematic or measurements | **UNRESOLVED; not configured** |
| Timer BREAK input | Unknown timer/channel and GPIO | Unknown | Unknown | Break polarity, filtering, and reset behavior unknown | No timer configuration or exact pin mapping | **UNRESOLVED; not configured; cannot substitute for independent inhibit** |
| Hall H1 | Unknown | Unknown | J3 contact unknown | Logic levels, pull-up, and idle state unknown | Connections document lists functional signals only | **UNRESOLVED; no Hall interface** |
| Hall H2 | Unknown | Unknown | J3 contact unknown | Logic levels, pull-up, and idle state unknown | Connections document lists functional signals only | **UNRESOLVED; no Hall interface** |
| Hall H3 | Unknown | Unknown | J3 contact unknown | Logic levels, pull-up, and idle state unknown | Connections document lists functional signals only | **UNRESOLVED; no Hall interface** |
| Hall supply / sensor return | Not MCU GPIO | J3 routing unknown | J3 contacts/order unknown | Voltage and source capability unknown | Motor/J3 notes explicitly require measurement | **UNRESOLVED; do not connect on assumptions** |
| Phase-current sense | Unknown ADC instance/channel | Unknown | Shunt amplifier/net unknown | Offset, polarity, range, and ADC limits unknown | No exact schematic or ADC configuration | **UNRESOLVED; not configured** |
| DC-link voltage sense | Unknown ADC instance/channel | Unknown | Divider/net unknown | Scaling, polarity, range, and ADC limits unknown | No exact schematic or ADC configuration | **UNRESOLVED; not configured** |
| Nucleo user LED LD2 | PA5 candidate | Unknown | Not an inverter signal | Reset pad state before application init; external board path not verified | Earlier standalone blink source and later ODR observation | **CANDIDATE; software toggling verified, assembled-board LED mapping not verified** |
| ST-LINK virtual COM TX | USART2_TX, PA2, AF7 candidate | Unknown | Not an inverter signal | Reset pad state before application init; external board path not verified | Earlier blink source and observed UART heartbeat | **CANDIDATE; UART output observed, assembled-board route not verified** |
| ST-LINK virtual COM RX | USART2_RX, candidate PA3, AF7 | Unknown | Not an inverter signal | Reset pad state before application init | Not used by diagnostics | **UNRESOLVED; unused** |

### Board-level connection context (not MCU mappings)

| Board connection | Documented function | Polarity / reset state | Evidence and status |
|---|---|---|---|
| IHM08M1 J1 | DC link `+VIN` and `GND` | Supply polarity must be checked at the actual board; no external supply in this task | **CANDIDATE:** board labels and planning notes; unpowered continuity/polarity verification remains open |
| IHM08M1 J16 | `OUT1`, `OUT2`, `OUT3` motor phases | Not applicable | **CANDIDATE:** connection notes record reported wire colors only; phase continuity remains unverified |
| IHM08M1 J3 | Hall supply, sensor return, H1/H2/H3 functional interface | Connector pin order and all signal levels unknown | **UNRESOLVED:** functional description only; connector orientation, wiring, and levels unverified |

## Reset, boot, halt, and power-loss analysis

This is a source-level analysis, not a measured board safety result.

| Condition | What this firmware/startup does | What remains unknown for the inverter |
|---|---|---|
| MCU reset / boot | Startup sets the stack, copies `.data`, clears `.bss`, then calls `main`. Diagnostics later configures PA5 and PA2 only. No motor timer or gate-control peripheral is initialized. | MCU pins are not driven by this application before `main`; board reset pulls, gate-driver input bias, boot-mode behavior, and whether PWM/header nets are pulled to an inactive state are unknown. |
| Debugger halt | No debug monitor, watchdog, or shutdown handler is configured. A halt generally leaves peripheral/GPIO state as last programmed. | No independent inhibit or gate-disable response to a halt is established. Future PWM code must not rely on CPU execution to keep the bridge disabled. |
| Firmware crash / unhandled exception | Vector entries use `Default_Handler`, which loops forever. It does not force any output safe or reset peripherals. | If any control pin had been configured before a fault, its pad/peripheral state may persist. Gate response and independent fault shutdown are unknown. |
| MCU power loss / brownout | Application does not handle PVD/BOR or coordinate a shutdown. GPIO configuration is lost as MCU power falls. | External driver supply may remain present; gate-enable and PWM receiver bias, level translation, back-powering, and power-sequencing behavior are unknown. |
| Timer break / hardware fault | No timer, BREAK input, comparator, or fault IRQ is configured in the diagnostics image. | Exact BREAK wiring/polarity, latch behavior, propagation delay, gate-driver shutdown path, and independence from MCU firmware are unknown. BREAK must not be assumed sufficient. |

**Conclusion:** the current image does not generate motor PWM or explicitly
enable the gate driver, but it does not establish a safe disabled hardware
state. No independent gate-disable path has been identified from evidence
available here. G1 remains **HOLD**.

## Safe initialization change proposal (not implemented)

Do not add inverter GPIO writes until the exact board schematic and connector
mapping, signal polarity, voltage domain, and reset bias are reviewed. Once
those are established, the first target-specific initialization should:

1. Establish an independently biased hardware inhibit before configuring
   peripheral alternate functions; keep it asserted throughout boot.
2. Preload known inactive output levels before changing pin modes, based on
   the verified input polarity and board schematic.
3. Keep all advanced-control timer outputs disabled (including main output
   enable), channels disabled, and timer outputs in verified inactive idle
   states. Do not start a timer as part of diagnostics.
4. Configure and latch the verified hardware fault/BREAK path before any
   future PWM work; prove its effect at the gate-driver inputs independently
   of CPU software. This is supplemental to, not a replacement for, the
   independent hardware inhibit.
5. On fault, reset, watchdog event, or loss of valid control, assert the
   hardware inhibit and latch a non-recovering fault. Re-enable must require
   a separately reviewed state transition and deliberate operator action.
6. Add software tests for state transitions and “outputs remain inhibited”
   decisions only after the hardware abstraction and signal meanings are
   specified. Unit tests cannot verify electrical polarity or fail-safe
   behavior.

No firmware initialization change is safe to implement while the signal
mapping and reset bias remain unknown.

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

- Record the MCU package marking and obtain the official schematic/manual
  matching the user-reported IHM08M1 MB1191-C01 / Rev C board.
- Obtain/review the exact NUCLEO-G474RE MB1367-G474RE-D01 schematic and the
  IHM08M1 schematic/revision, including shield-header routing and voltage
  domains.
- Verify whether PA5 and PA2 are unused by the stacked IHM08M1 assembly.
- Identify every high/low PWM timer output and its receiver, then verify the
  gate-driver disable path, polarity, reset bias, and behavior on reset,
  debugger halt, crash, and MCU power loss.
- Identify the hardware fault/BREAK wiring and independently verified
  shutdown path; do not rely on a software timer BREAK configuration alone.
- Identify current-sense ADCs and DC-link voltage sensing from the exact board
  revision; keep all motor PWM disabled.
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
