# M4 — Hall sensor diagnostics preparation and test request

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
CN10-25/R84. Sheet 2 shows series-resistor and clamp/conditioning components
on the Hall signals. UM1996 Rev 4 §4.2.1 says +5 V and GND are provided for
the sensors and describes JP3 for sensor pull-ups; the manual's jumper table
lists JP3 **closed** for enabling the Hall/encoder pull-up circuit.

Those statements do not prove the installed board's component population,
JP3 state, actual voltage at the MCU pad, DB42S03 output compatibility, or
that the version 3 schematic applies to MB1191-C01 Rev C. Do not rely on the
clamp network as an approved level shifter without checking its exact circuit,
population, tolerances, and operating conditions.

### STM32 voltage limits and debug-pin conflicts

The STM32G474RE datasheet is the required source for the exact pad type,
input-voltage limits, and absolute maximum ratings for PA15, PB3, and PB10.
ST's datasheet endpoint was unavailable during this review, so no numerical
pin voltage limit or 5 V-tolerant claim is made. Until that is verified,
treat the MCU pins as **not 5 V tolerant** and do not connect an unverified
Hall output.

- PA15 is also the JTAG `JTDI` alternate-function pin.
- PB3 is also `JTDO/TRACESWO`; enabling SWO tracing conflicts with using PB3
  as Hall H2.
- Keep the debugger in **Serial Wire (SWD)** mode; do not switch to full JTAG.
  Leave SWO disabled when using PB3 as an input. These Hall pins are not the
  SWD clock/data pins PA14/PA13.
- USART2 TX on PA2 is separate from the Hall pins. The existing diagnostics
  UART heartbeat does not verify Hall pin behavior.

Confirm these pin alternate functions and per-pin tolerance against the exact
STM32G474RE datasheet and the selected debugger configuration before enabling
the target adapter.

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

No PWM, gate-control, Hall GPIO activation, or firmware flash is part of M4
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
   and obtain the exact STM32G474RE per-pin input/absolute-maximum limits.
   If either remains unknown, stop before connecting the motor Hall cable.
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
   relative to J3 GND using the approved accessible test point. Rotate the
   unpowered motor slowly by hand and allow the AM33C reading to settle at
   each position. Record the three settled logic levels and connector/pad
   measurement point. The meter is not fast enough to establish transition
   timing or guarantee every edge; use no conclusion about speed or legal
   transition order from these static readings.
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
| STM32 pin limits | Exact per-pad tolerance and absolute maximum not confirmed from accessible datasheet | Blocker; no 5 V compatibility claim |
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
- ST, **STM32G474RE datasheet** (required to finish pad-limit review; not
  retrievable in this review):
  https://www.st.com/resource/en/datasheet/stm32g474re.pdf
