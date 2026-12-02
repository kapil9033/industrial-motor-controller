# M8.8 — Hall interface validation and live UART capture

**Status: USB-only Hall diagnostics captured; voltage readings are user-reported
and were not independently measured in this workspace.** G1 remains **HOLD**.
The Jesverty supply remains disconnected. This document does not authorize
powering the inverter, changing hardware, flashing firmware, or enabling
PWM/gate control.

The user confirms the Nanotec Hall connector is connected to IHM08M1 J3.
Do not disconnect it, unplug it, or disturb its routing.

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
Manufacturer-specified electrical compatibility with the IHM08M1/STM32
interface remains undocumented. The measured M8.8 behavior on the installed
setup is recorded below; do not generalize it to untested conditions or infer
sensor electrical ratings from the +5 V wire label or DB42S02 documentation.

### M8.5 first static J3 readings

With USB-only power and the Jesverty supply disconnected, the user reported
J3 +5V-to-GND at **5.0 V**, J3 A+/H1, B+/H2, and Z+/H3 each at **3.3 V**
relative to GND, and Nucleo JP5 set to **5V-STLK**. These are
**USER_MEASURED** and were not independently verified. Three static HIGH
readings are consistent with pull-ups and do not establish shaft-dependent
switching or compliance at the MCU inputs.

The schematic identifies the Nucleo Morpho header **CN10 pin 25** as the
MCU-side H3/PB10 point after Hall conditioning from J3 Z+. Confirm safe
physical access with the boards stacked before using it. PB10's GPIO
operating input range is VSS − 0.3 V to VDD + 0.3 V, or **−0.3 V to
3.6 V** with VSS at 0 V and VDD measured at 3.3 V (ST DS12288, Table 17).

The proposed M8.5 follow-up is a single-channel DC voltage check at CN10-25
relative to verified ground, with the existing Hall harness connected and
only USB power. After separate approval, use a verified, safely accessible
contact and slowly rotate the unpowered shaft by hand, pausing at stable
positions. Record MCU VDD and whether H3 repeatedly settles at distinct LOW
and HIGH levels. A steady HIGH leaves switching unproven. This check
establishes only steady-state behavior on H3. It cannot rule out transients
or qualify the other channels. For M8.5, Hall-ON flashing remains blocked
pending electrical compatibility review, and G1 remains HOLD. The later
M8.8 capture below was a separately approved event.

### M8.8 user-reported measurements

On 2026-11-27, the user reported that the Hall connector is connected to J3,
the Jesverty supply is disconnected, and J3 +5V-to-GND measured 5.0 V with
USB-only power. The user also reports that the H1/PA15, H2/PB3, and H3/PB10
signals change while manually rotating the shaft. Initial MCU-side readings
were reported as H1=3.3 V, H2=0.5 V, and H3=0.5 V. These are **USER_MEASURED**
results, not independently observed here. The rotor position and whether
each reported value represents a stable HIGH or LOW were not specified.

The initial readings did not include an H3 HIGH voltage, so PB10 compatibility
was initially unverified. With MCU VDD at 3.3 V, PB10's normal operating input
must remain within VSS-0.3 V to VDD+0.3 V (nominally -0.3 V to 3.6 V); the
4.0 V absolute maximum is not an operating target. The follow-up measurement
below records the requested H3 HIGH at the MCU-side signal path. Do not probe
the MCU package; if a connector/test point cannot be safely accessed, use an
appropriate breakout instead.

Follow-up measurement supplied by the user: H3 measured **3.3 V HIGH** at the
MCU-side path `J3 Z+ -> Hall conditioning -> CN10-25 -> PB10`, with MCU VDD
reported as **3.3 V**, while rotating through H3 HIGH. This is
**USER_MEASURED**, not independently observed in this workspace. The reported
level is within PB10's nominal 3.6 V operating ceiling for that measured
condition. The meter model and measurement uncertainty were not supplied;
this is not a guarantee about untested power sequences or conditions.

### M8.8 live UART capture

After separate user approval, the Hall-ON diagnostics image was built with
Arm GNU Toolchain 15.2.Rel1, flashed with OpenOCD, and reported `Verified OK`.
The 30-second USART2 capture ran at 115200 8-N-1 while the user slowly rotated
the motor shaft; the Jesverty supply remained disconnected. The first captured
heartbeat was `#3` because UART monitoring attached after reset. Heartbeats
continued through `#9`.

Observed repeating raw code order (H1=bit 0, H2=bit 1, H3=bit 2):

```text
3 -> 1 -> 5 -> 4 -> 6 -> 2 -> 3
```

One captured cycle, including the UART bit labels:

```text
HALL H1=1 H2=1 H3=0 code=3 map=UNCONFIGURED
HALL H1=1 H2=0 H3=0 code=1 map=UNCONFIGURED
HALL H1=1 H2=0 H3=1 code=5 map=UNCONFIGURED
HALL H1=0 H2=0 H3=1 code=4 map=UNCONFIGURED
HALL H1=0 H2=1 H3=1 code=6 map=UNCONFIGURED
HALL H1=0 H2=1 H3=0 code=2 map=UNCONFIGURED
```

All six valid Hall codes (001, 010, 011, 100, 101, 110) appeared. No invalid
`000` or `111` state was observed in this capture. The raw UART lines were
marked `map=UNCONFIGURED`; this records the observed order only and does not
establish commutation phase alignment or a configured motor direction. PWM,
commutation, and gate-driver controls remained unconfigured.

### M9 user-observed sequence and decoder profile

The user supplied the USB-only UART order `6 -> 2 -> 3 -> 1 -> 5 -> 4 -> 6`
as the sequence observed during the manual rotation direction used in that
test. It is recorded as **USER_OBSERVED**, not manufacturer-verified. H1 is
bit 0, H2 bit 1, and H3 bit 2. This cycle is rotationally equivalent to the
M8.8 captured order above; neither order identifies mechanical clockwise or
counterclockwise rotation.

The DB42S03-specific profile
`firmware/motor_control/include/motor_control/profiles/db42s03_hall_profile.hpp`
uses `{6, 2, 3, 1, 5, 4}` as logical forward, meaning only the direction
matching the recorded manual test order. Its reverse means the opposite order.
The profile is used by the Hall diagnostics target, not generic STM32 GPIO
code. The profile does not configure commutation or phase alignment.

### M9 USB-only UART validation

Arm GNU Toolchain 15.2.Rel1 built the Hall-ON image. Both host CTest
targets and all five Python motion-model tests passed. After approval,
OpenOCD reported `Verified OK` and reset the target.

The UART capture recorded heartbeats #4 through #24. Removing heartbeat
text recovered 79 Hall frames, including two split by heartbeat output.
All recovered frames reported zero decoder errors. Transition counts rose
from 1 to 269, with 38 gaps between reported counts. All 40 pairs with a
one-count increment matched the configured sequence and reported direction.
One frame reported reverse at count 138. Sustained reverse reporting
during a deliberate shaft reversal and complete UART delivery remain open.
G1 remains HOLD.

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

J3 contact numbering in the schematic is: 1=H1, 2=H2, 3=H3, 4=+5V, 5=GND.
This identifies schematic contacts, **not the connector's physical viewing
orientation**. The board silkscreen, pin-1 mark/key, and the already-connected
harness orientation have not been independently verified. Do not orient a
probe or connector from wire colors alone.

The +5V contact is shown as a board 5V net and is associated with the Nucleo
Hall/encoder power contact CN7-18. Whether USB-only powering makes this rail
live, its source/current capability in the installed jumper configuration,
and whether any power path can energize other inverter circuitry have not
been established from the IHM schematic alone. Verify the MB1367 power
selection and ST power-path documentation before any proposed USB-only test;
do not infer that "USB only" guarantees J3 is unpowered or the inverter is
disabled.

Power-sequencing concern: if J3 +5V or an external Hall output is present
while the Nucleo 3V3 rail is absent or ramping, the schematic's Schottky clamp
may conduct into the 3V3 rail through the series resistor. This can cause
injection/back-powering; the 1.8 kOhm resistor and clamp drawing alone do not
prove safe current, PB10 compliance, or behavior while either board is
unpowered. Do not test this partial-power condition. Keep all external motor
power disconnected and do not source J3 from another supply.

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

`reset_baseline()` clears only the previous-state reference and direction,
preserving counters and the last sample validity. A future timer/sampling
policy can call this after its approved stale-signal timeout; this code does
not measure time or choose a timeout duration. Tests confirm that the next
valid sample becomes a baseline rather than inventing transitions.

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

## AM33C measurement request — requires separate explicit approval

**Request:** approve only the following logic-level checks after the listed
prerequisites are satisfied. No check has been performed. This request
requires explicit approval before measurement and is not an authorization to
apply motor power or probe an unverified connector.

### Preconditions and stop conditions

1. Keep the Jesverty supply physically disconnected from J1; no battery or
   other external motor/DC-bus source connected. Do not move any jumper,
   solder bridge, cable, or connector. The Hall harness was previously
   reported connected to J3; its present state is unknown, so treat it as
   connected until established without disturbing it under a separately
   approved, all-power-off inspection.
2. Before powering anything, confirm the IHM08M1 board marking, J3 silkscreen
   pin-1 mark/key, and the physical orientation of the existing harness.
   The schematic contact order is listed above, but physical orientation and
   version 3 applicability to the user-confirmed MB1191-C01 Rev C remain
   unverified. If identification is ambiguous, stop.
3. Obtain Nanotec confirmation of DB42S03 Hall supply range/output topology
   and obtain qualified review of the IHM08M1 clamp/power-sequencing path.
   The STM32G474RE pad limits are documented above, but this does not establish
   that the board conditioning keeps PB10 within its operating range. If the
   motor/interface limits remain unknown, stop before connecting the Hall
   cable.
4. Confirm the exact Nucleo USB-only power path, jumper positions as found,
   whether J3's +5V is sourced, and how the IHM logic/power stage is isolated.
   If any path is uncertain, stop; do not try another supply or change
   jumpers.
5. Use the AstroAI AM33C only in DC-voltage mode, with the black lead in COM
   and red lead in the V/Ohm jack. Confirm the meter's manual and
   input limits first. Never use resistance/continuity/current mode on a
   powered circuit. Do not place a probe where it could bridge adjacent pins.

### Candidate test points (must be physically checked; not authorization)

The schematic candidate points are J3 contacts 1–5 and their routed Nucleo
Morpho contacts: H1 at CN7-17, H2 at CN10-31, H3 at CN10-25, plus a suitable
documented ground. These are connector/header contacts, not permission to
probe the STM32 package. Actual exposure/access with the boards stacked,
connector occupancy, probe clearance, and shorting risk have not been
confirmed. Prefer an existing, labeled, accessible test point or a qualified
insulated breakout installed only under separate approval. If any pin cannot
be identified and contacted without risk of bridging adjacent pins, do not
measure it.

### Branch A — harness left connected as found

Only after all preconditions and a specific measurement approval:

1. Leave the Hall cable and all jumpers untouched. Keep J1 unpowered and the
   Jesverty disconnected. Use no external sensor supply.
2. With the boards unpowered, connect insulated meter leads only to verified,
   accessible J3-4 (+5V) and J3-5 (GND) test contacts; avoid hand-held probes
   on adjacent connector pins. If safe contact is not available with the plug
   seated, stop rather than back-probe or unplug it.
3. If the approved USB-only power path is confirmed, power only through the
   existing approved Nucleo USB/ST-LINK arrangement and record the J3 supply
   reading. This is the proposed **first logic-only measurement**. Stop on
   unexpected power-stage activity, an out-of-range/unstable reading, or
   ambiguity. Do not infer safety from the reading.
4. Hall output measurements at J3 and MCU-side Morpho contacts require
   separate approval, known sensor output limits, reviewed clamp/power
   sequencing, and safely accessible points. Keep the shaft stationary.
   Do not rotate the motor during the initial static test.

### Branch B — harness disconnected

This branch is **not the current assumption**. It requires separate
authorization to disconnect, with all supplies removed and stored energy
verified discharged, and only after the user confirms the lead can be
identified and safely handled. Do not disconnect it as part of this plan.
After such authorization, the initial board-only check may measure J3-4 to
J3-5 and then each J3 Hall input to J3 ground to characterize the installed
JP3 pull-up state. This would test the unloaded interface only; it would not
measure DB42S03 Hall outputs or prove compatibility. Never change JP3.

Any later sensor-output test or slow hand-rotation test needs its own approval
and confirmed electrical limits. The AM33C is not fast enough to establish
transition timing or guarantee every edge; it cannot establish a legal
transition sequence or speed.

Stop immediately for any reading outside the reviewed limits, unexpected
powering, motor movement/energization, warm components, or any ambiguity.
Remove USB before any approved connection change. Leave G1 HOLD.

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
| Harness state | Previously reported connected to J3; current state not rechecked | Treat as possibly connected; do not unplug |
| J3 orientation/access | Schematic contact numbering known; physical orientation and safe test access not verified | Confirm markings and safe contacts before approval |
| USB-only J3 supply | J3 is on the 5V net; exact powered state/current path in installed jumper configuration unknown | Verify power-path documentation; no external supply |
| Measurement | No DMM measurements made | Await specific user approval |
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

## M6 software/build validation

- Expanded host suite: **passed, 2/2 tests**, then passed 20 repeated runs.
  Coverage includes invalid Hall states, missed states, forward/reverse
  transitions, timeout re-baselining, full-queue drops and recovery, and a
  concurrent single-producer/single-consumer queue test. The test sequence is
  synthetic and explicitly not a measured motor sequence.
- A separate `hall_integration` ELF links the decoder and telemetry with the
  Arm GNU Toolchain 15.2.Rel1 newlib/libstdc++ runtime. The runtime resolves
  `memset`; the map shows it linked from target `libc.a`. Link is
  `--no-undefined`, clean, and emits no warnings.
- C++ ABI: Cortex-M4 Thumb-2, hard-float AAPCS (`Tag_ABI_VFP_args: VFP
  registers`). `__libc_init_array` is linked and called by the separate
  startup before `main`; `.init_array` is retained. The nontrivial global
  decoder constructor is present. No heap, exception, RTTI, unwind, or atomic
  runtime helper symbols are present. The compile-time 32-bit lock-free atomic
  assertion passes. Queue tests validate the documented one-producer/one-
  consumer ordering; the dropped-frame counter is producer-context-only.
- Hall integration ELF: `arm-none-eabi-size` reports `text=1804`,
  `data=4`, `bss=288` bytes. The 4-byte `data` accounting is the `.init_array`
  constructor pointer located in FLASH; the actual RAM `.data` section is
  0 bytes. The load image is 1,808 bytes. Linker reports 1,808 / 524,288
  bytes FLASH (0.34%) and 288 / 131,072 bytes RAM (0.22%). Linker map:
  `build/stm32g474re-hall-integration/stm32g474re_hall_integration.map`.
- The existing V0.2 diagnostics ELF was built separately and remains
  unchanged in source: `.text=1464`, `.data=0`, `.bss=0`; Hall integration
  code is not linked into it.
- The integration app uses an all-zero invalid mapping, fails closed, and
  performs no GPIO, Hall, timer, PWM, gate-driver, ADC, or UART initialization.
  It is build evidence only, not authorized to flash.
- The timeout test verifies `reset_baseline()` behavior. No elapsed-time
  source, timeout threshold, or automatic timeout policy has been implemented;
  those remain a future firmware decision.

## M7 physical-verification preparation

The M7 physical inspection worksheet is
[m7_physical_inspection_worksheet.md](m7_physical_inspection_worksheet.md).
It records each physical item as UNKNOWN until directly observed; it is not
authorization to handle hardware or measure. In particular:

- The Hall harness was previously reported connected to J3. Its current
  state is unknown; treat it as possibly connected and do not disturb it.
- The recorded schematic route associates IHM J3-4 (+5V) with Nucleo
  CN7-18, but the exact installed MB1367 USB/ST-LINK power path through its
  power-selection configuration has not been traced in the M7 evidence.
  The ST PDF endpoint was unavailable and no repository PDF copy was
  available for reinspection.
- The board is user-confirmed as MB1191-C01 Rev C; the IHM schematic remains
  labeled version 3 and applicability to that board revision is not
  established.
- The proposed first reading is static DC voltage J3-4 to J3-5 only after
  the USB path, safe access, and numeric board/sensor voltage limits are
  documented and separately approved. With no safe access to an occupied J3,
  do not back-probe or unplug: leave the measurement blocked.
- Nominal expectation is +5V, but no numeric acceptance band is established.
  Require a documented overlap between the exact board output range and the
  DB42S03 Hall supply range. No voltage was measured; G1 remains HOLD.
- M7 host CMake build and CTest passed **2/2 tests**. A fresh target
  configuration succeeded, but the integration build failed because the
  installed ARM GCC 16.2.0 has no target C++ standard-library headers
  (`<array>` is missing; compiler configured `--without-headers`). The
  integration ELF retained in `build/` is the prior M6 artifact, not a
  successful M7 rebuild. The standalone diagnostics target rebuilt
  successfully; its Hall GPIO adapter remains separate and unlinked. No
  diagnostic source was modified and no firmware was flashed.
