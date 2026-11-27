# M5 — Hall compatibility and target-build validation

**Status: PREPARATION ONLY — no electrical measurements taken or authorized.**
G1 remains **HOLD**. The Jesverty supply remains disconnected. This document
does not authorize powering the inverter, connecting the Hall harness,
changing hardware, flashing firmware, or enabling PWM/gate control.

## Hardware identity and schematic applicability

The user confirms the installed expansion board is **X-NUCLEO-IHM08M1,
MB1191-C01 Rev C**. This board identity is accepted as user-confirmed. The
separate remaining document question is that the ST schematic obtained for
review is titled “X-NUCLEO-IHM08M1 Schematic diagram version 3” and does not
name MB1191-C01 Rev C. The signal routes are therefore useful schematic
evidence, but the schematic-to-revision match and installed component options
have not been independently established. Nothing here disputes the user's
board identification.

## Electrical compatibility findings

### Nanotec DB42S03

The official one-page DB42S03 drawing lists the Hall harness functions and
colors as red `+5V`, blue `H1`, white `H2`, green `H3`, and black `GND`.
This verifies the documented nominal harness pin functions; it does **not**
specify the Hall IC output topology (push-pull/open-collector), output
high/low limits, permitted sensor-supply range, current, or output leakage.
Therefore direct electrical compatibility with either a 3.3 V STM32 input or
the IHM08M1 Hall interface is **not established**. Do not infer sensor
electrical characteristics from the +5 V wire label or from DB42S02
documentation.

### IHM08M1 Hall conditioning

The inspected version 3 schematic shows J3 as a five-contact interface
`A+/H1`, `B+/H2`, `Z+/H3`, `5V`, and `GND`. The schematic routes H1 to PA15
through CN7-17/R79, H2 to PB3 through CN10-31/R81, and H3 to PB10 through
CN10-25/R84. Sheet 2 depicts 1.8 kOhm series resistors (R30/R31/R32), Schottky
clamp diodes D2/D3/D4 between the signal nets and 3V3, 10 kOhm pull-ups
(R27/R28/R29) to 3V3 enabled through JP3, and 10 pF capacitors to ground.
R33/R34/R35 are marked 4.7 kOhm N.M. (not mounted). Sheet 3 depicts R79/R81/
R84 as 0-ohm links to the Nucleo nets. UM1996 Rev 4 §4.2.1 says +5 V and GND
are provided for sensors and JP3 is for sensors requiring external pull-up;
its jumper table lists JP3 **closed** for enabling those pull-ups.

This is schematic topology only. The clamp network is not accepted as a
verified level shifter: actual fitted components, JP3 state, diode behavior
and current during normal or partial-power operation, MCU-pad voltage, and
schematic applicability to MB1191-C01 Rev C remain unverified. In particular,
do not infer that the network protects PB10 under all power sequences.

### STM32 voltage limits and debug-pin conflicts

ST STM32G474RE datasheet DS12288 Rev 6 Table 12 (PDF pp. 67–68) identifies
PA15 as `FT_f`, PB3 as `FT`, and PB10 as `TT_a`. Tables 14–15 (PDF pp. 82–83)
give absolute-maximum and injection-current limits; Table 17 (PDF p. 84)
gives operating input-voltage ranges:

| Pad | Datasheet I/O type | Operating input range | Absolute-maximum input range | Meaning here |
|---|---|---|---|---|
| PA15 | FT_f | -0.3 V to min(min(VDD, VDDA) + 3.6 V, 5.5 V) | VSS - 0.3 V to min(VDD, VDDA) + 4.0 V | 5 V-tolerant type under datasheet conditions |
| PB3 | FT | -0.3 V to min(min(VDD, VDDA) + 3.6 V, 5.5 V) | VSS - 0.3 V to min(VDD, VDDA) + 4.0 V | 5 V-tolerant type under datasheet conditions |
| PB10 | TT_a | -0.3 V to VDD + 0.3 V | VSS - 0.3 V to 4.0 V | Not 5 V tolerant; at VDD=3.3 V, normal operating input must not exceed 3.6 V |

Absolute-maximum ratings are stress limits, not recommended operating
voltages. Table 15 specifies injected current on FT/TT pins as -5 mA to 0 mA
per pin and a total absolute injection-current limit of 25 mA; Table 14/15
notes that positive injection is not supported. Do not use these stress
ratings as an interface design allowance. Do not apply 5 V directly to PB10.
Even for PA15/PB3, 5 V tolerance at the MCU pad does not establish that the
motor, board circuit, or powered-off MCU tolerates the same connection.

At reset, the datasheet identifies PA15/PB3 as JTAG/SW debug alternate-
function pins; PA15 has an internal pull-up. PB10 is not a JTAG/SW debug
conflict. The pin-table note says all other I/Os are floating inputs during
and after reset unless otherwise specified; PB10 has no reset pull specified.
PA15 is `JTDI`; PB3 is `JTDO-TRACESWO`. Keep debugger configuration in SWD
mode, do not enable SWO while PB3 is a Hall input, and verify that the
application actually configures each pad as input with no pull before any
future Hall sampling. USART2 TX on PA2 is separate.

- PA15 is also the JTAG `JTDI` alternate-function pin.
- PB3 is also `JTDO/TRACESWO`; enabling SWO tracing conflicts with using PB3
  as Hall H2.
- Keep the debugger in **Serial Wire (SWD)** mode; do not switch to full JTAG.
  Leave SWO disabled when using PB3 as an input. These Hall pins are not the
  SWD clock/data pins PA14/PA13.
- USART2 TX on PA2 is separate from the Hall pins. The existing diagnostics
  UART heartbeat does not verify Hall pin behavior.

The MCU pad classifications and limits are **datasheet-verified**; actual
voltage delivered through the installed IHM08M1 circuit and sensor remains
**unverified**. Keep the target adapter inactive until board-level
compatibility is established.

## Prepared firmware behavior

The portable decoder is in
`firmware/motor_control/include/motor_control/hall_decoder.hpp`. It requires
an explicit six-state forward sequence; no motor-specific order is assumed.
The mapping must contain each valid code once and every adjacent/wraparound
pair must differ by one bit. The raw bit encoding is H1=bit 0, H2=bit 1,
H3=bit 2. Codes `000` and `111` are invalid. The first valid code establishes
a baseline. Adjacent steps in the configured sequence count as forward;
adjacent reverse steps count as reverse. Non-adjacent changes increment the
error count and resynchronize at the new valid state. Invalid codes clear the
baseline; counters saturate rather than wrap.

The fixed-size telemetry formatter and single-producer/single-consumer byte
queue are in `firmware/communication/include/communication/hall_telemetry.hpp`.
Frames contain `state`, `valid`, `transition_count`, `direction`, and `errors`.
Publishing is nonblocking: a full queue rejects the whole frame and records a
dropped-frame count. A future USART2 transmit-empty ISR can pop one byte with
`try_pop`; it must not format strings, wait for the UART, or block. This
telemetry queue is prepared and host-tested but is not connected to the
current diagnostics UART.

`firmware/target/stm32g474re/diagnostics/hall_gpio_adapter.c` is a separately
compiled, prepared adapter. It configures PA15/PB3/PB10 as inputs with no
internal pulls and reads the three-bit state. It is **not linked into the
diagnostics ELF and is not called by `main`**. Do not invoke it until the
electrical and debug checks above are signed off.

No PWM, gate-control, Hall GPIO activation, or firmware flash is part of this
preparation.

## Draft AM33C measurement request — requires explicit user approval

**Request:** approve only the following logic-level checks after the listed
prerequisites are satisfied. No check has been performed. This request
requires explicit approval before measurement and is not an authorization to
apply motor power or probe an unverified connector.

### Preconditions and stop conditions

1. Keep the Jesverty supply physically disconnected from J1; no battery or
   other external motor/DC-bus source connected. Do not move any jumper,
   solder bridge, cable, or connector as part of this check. If the current
   Hall-cable connection state is unknown, stop rather than inspect by
   manipulating it.
2. Before powering anything, confirm the IHM08M1 board marking and J3 pin-1
   orientation from its silkscreen/documentation. Resolve the version 3
   schematic applicability or have a qualified reviewer verify continuity
   against the installed board while all power is removed.
3. Obtain Nanotec confirmation of DB42S03 Hall supply range/output topology
   and obtain qualified review of the IHM08M1 clamp/power-sequencing path.
   The STM32G474RE pad limits are documented above, but this does not establish
   that the board conditioning keeps PB10 within its operating range. If the
   motor/interface limits remain unknown, stop before connecting the Hall
   cable.
4. Confirm from the exact board power documentation that the proposed
   Nucleo USB-only configuration cannot energize the inverter power stage and
   determine whether it powers J3's +5 V. If this cannot be established,
   stop; do not try a different supply or change jumpers.
5. Use the AstroAI AM33C only in DC-voltage mode, with the black lead in COM
   and red lead in the V/Ohm jack. Confirm the meter's manual and
   input limits first. Never use resistance/continuity/current mode on a
   powered circuit. Do not place a probe where it could bridge adjacent pins.

### Requested checks (only after approval)

1. If all preconditions have been reviewed and the current Hall cable is
   already disconnected, use only the existing approved Nucleo USB/ST-LINK
   arrangement; do not alter any wiring or flash firmware. Verify the
   heartbeat/UART remains as previously observed. If the Hall cable is
   connected or its state is unknown, stop; changing it requires separate
   authorization and is outside this request.
2. If and only if the power path and J3 pinout have been verified, use the
   AM33C on an appropriate DC-voltage range to check J3 `5V` relative to J3
   `GND`. Stop if the reading is outside the confirmed motor-sensor supply
   range, unstable, or inconsistent with the schematic.
3. Only after Nanotec supply/output ratings, the board conditioning, and MCU
   limits have been reviewed, request separate approval to connect the Hall
   harness. Do not infer connector orientation from wire colors alone.
4. If that separate approval is granted, measure one Hall output at a time
   relative to J3 GND using only an approved, already accessible test point.
   Do not probe an MCU package pad directly. If no MCU-side test point is
   identified in the approved procedure, stop and do not infer MCU-pad
   voltage from a J3 reading. With the motor stationary, record each Hall
   signal at J3 and, only if approved and accessible, the MCU-side node,
   including supply state and exact measurement point.
   Only after an additional approval and confirmed safe supply/output limits,
   rotate the unpowered motor slowly by hand and record settled levels at
   several positions. The AM33C is not fast enough to establish transition
   timing or guarantee every edge; these readings cannot establish legal
   transition order or speed.
5. Stop immediately for any reading outside the reviewed MCU/interface
   limits, unexpected board powering, a moving/energized motor, or any
   ambiguity. Disconnect USB before changing any connection. Leave G1 HOLD.

Do not continue to gate-input checks, PWM, or external motor power based on
these Hall measurements.

## Evidence and blockers

| Item | Finding | Status |
|---|---|---|
| DB42S03 Hall wire functions | `+5V`, H1, H2, H3, GND listed in official one-page drawing | Manufacturer-documented pin functions; detailed electrical output specs unresolved |
| IHM08M1 Hall routes | H1 PA15/CN7-17; H2 PB3/CN10-31; H3 PB10/CN10-25 | Schematic trace; installed routing/levels pending verification |
| IHM08M1 supply/pull-up | +5 V/GND at J3; JP3 enables Hall pull-up, manual default CLOSED | Documented function; actual JP3/power state unverified |
| STM32 pin limits | PA15 FT_f, PB3 FT, PB10 TT_a; DS12288 Rev 6 Tables 12, 14, 15, 17 | Datasheet verified; PB10 is not 5 V tolerant |
| Hall interface voltage | Sheet 2 shows series resistors, 3V3 Schottky clamps and JP3 pull-ups | Schematic verified only; fitted population and pad voltage pending |
| Installed schematic match | Board identity user-confirmed as MB1191-C01 Rev C; ST schematic labels version 3 | Applicability still unconfirmed separately from board identity |
| Measurement | No DMM measurements made | Await explicit user approval |
| Safety state | No independent gate inhibit established | G1 HOLD |

## Sources

- Nanotec, **DB42S03**, official product drawing (one page), accessed for
  connector function and wire colors:
  https://www.nanotec.com/fileadmin/files/Datenblaetter/BLDC/DB42/DB42S03.pdf
- ST, **UM1996 Rev 4**, §4.2.1 and Tables 1/3/4:
  https://www.st.com/resource/en/user_manual/um1996-getting-started-with-xnucleoihm08m1-lowvoltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
- ST, **X-NUCLEO-IHM08M1 schematic version 3**, sheets 2–3:
  https://www.st.com/resource/en/schematic_pack/x-nucleo-ihm08m1_schematic.pdf
- ST, **STM32G474RE datasheet DS12288 Rev 6**, Tables 12, 14, 15, and 17,
  PDF pp. 67–68 and 82–84 (locally reviewed for M5):
  https://www.st.com/resource/en/datasheet/stm32g474re.pdf

## M5 build validation

- Host CMake build and CTest: **passed, 2/2 tests**.
- Installed Homebrew ARM GCC 16.2.0 is configured `--without-headers`; its
  target C++ include directories and sysroot are absent, which explains the
  missing `<array>`. It must not be pointed at macOS C++ headers. The official
  Arm GNU Toolchain 15.2.Rel1 supplies the target headers and libraries.
- Existing diagnostics ELF: built with the installed ARM GCC 16.2.0 without
  warnings; ELF `.text` and `.bin` are 1,464 bytes, `.data`/`.bss` are 0 bytes.
  The ELF has no undefined symbols. The Hall adapter remains a separate object
  and is not linked into the ELF.
- Hall C++ objects: compiled separately with Arm GNU Toolchain 15.2.Rel1,
  Cortex-M4 Thumb, hard-float, C++17, `-ffreestanding`, `-fno-exceptions`,
  `-fno-rtti`, and warning flags; no warnings. Object `.text`: decoder 338
  bytes, telemetry 593 bytes. The compile verifies the target headers and
  lock-free 32-bit atomic assertion; neither object is linked or activated.
- `hall_telemetry.o` has one unresolved `memset` reference. The Arm toolchain
  provides target `libc.a`; a future link from the current `-nostdlib`
  diagnostics target must deliberately provide a compatible `memset` (or
  link the selected target C library). No host/macOS headers were used.
- The portable production sources use fixed-size storage, with no dynamic
  allocation, exceptions, or RTTI. No atomic runtime helper was emitted; the
  compile-time lock-free 32-bit atomic requirement passed.
- No Hall C++ object was added to the diagnostics ELF. No firmware was
  flashed, no measurement was made, and no hardware setting was changed.
