# Firmware V0.2 pin mapping and verification status

**Status: G1 HOLD — no inverter activation, motor power, or PWM.** This records
schematic traces and user-reported physical route checks; it is not independent
verification or authorization to energize.

## Evidence labels

- **USER_CONFIRMED** — user reports the observation or check was completed;
  underlying measurements or records may not be available for independent
  review.
- **SCHEMATIC_VERIFIED** — the named route is shown in an inspected official
  schematic or manual.
- **BOARD_VERIFICATION_PENDING** — schematic route identified, but installed
  board revision, assembly options, continuity, voltage levels, or behavior
  have not been independently verified.
- **UNRESOLVED** — the evidence does not establish a safe unique route or
  electrical behavior.

The user visually confirmed the installed inverter board label as
X-NUCLEO-IHM08M1 MB1191-C01 / Rev C on 2026-12-01 and reports it is the
current production revision. The user also confirms that the ST IHM
schematic version 3 applies to the installed board. The supporting
revision-matched record was not attached in this workspace, so applicability
is **user-confirmed, not independently verified here**. Treat all IHM mappings
below as schematic traces; the reported route checks have not been independently
reviewed in this workspace. See
[references.md](references.md) for documents and pages reviewed.

The user also confirms that route continuity, fitted solder bridges, and
jumper states were checked against the installed boards on 2026-12-01.
Per-net readings, bridge identities, and jumper positions were not transcribed
here. Electrical levels, dynamic behavior, and the remaining protection checks
are still pending.

## Target identification

The MCU board is NUCLEO-G474RE, MB1367-G474RE-D01. The official board schematic
identifies the G474RE variant, MB1367, Revision D 01, dated 26-Sep-2025. The
previous OpenOCD read of DBGMCU IDCODE `0x20036469` is consistent with the
STM32G474 family. The user reports the fitted part as STM32G474RET6 in LQFP64
and confirms its package/ordering code against a reliable board record; that
record was not attached in this workspace.

The IHM schematic's sheet 3 assigns GPIOs and Morpho connector contacts. The
MB1367 schematic's PDF page 5 (sheet 4 of 8) contains the CN7/CN10 connector
mapping. UM1996 Rev 4 Tables 3 and 4 independently list the IHM08M1 Morpho
contacts and associated signal names/bridge references. The pin traces below
combine those sources. The user reports checking installed-board routes,
continuity, solder bridges, and jumper states; specific bridge identities,
jumper positions, and measurement results are not recorded here.

The AF6 designations in the PWM table are STM32G474 alternate-function
candidates; the MCU datasheet/pin alternate-function table was not independently
inspected during this review. The schematic-verified status applies to the
GPIO/peripheral/net route, not to that AF designation.

## Inverter control and protection signals

| Function | STM32 GPIO / peripheral | Nucleo Morpho contact | IHM08M1 contact / net | Polarity and reset assessment | Classification |
|---|---|---|---|---|---|
| Phase U high side | PA8, TIM1_CH1, AF6 | CN10-23 | CN10-23, `UH` / `TIM1_CH1`, R56 | UM1996 Table 7 lists high-side drive active-high. Reset pad mode is not driven by this application; board-level idle behavior remains unmeasured. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Phase U low side | PA7, TIM1_CH1N, AF6 | CN10-15 | CN10-15, `UL` / `TIM1_CH1N`, R58 | UM1996 Table 7 lists low-side drive polarity active-low. Its SDK parameter is not proof of actual L6398 input idle polarity. | **SCHEMATIC_VERIFIED** primary route; **BOARD_VERIFICATION_PENDING** |
| Phase U low-side alternate | PB15 is shown as an alternate option on IHM sheet 3; do not assume it is a valid TIM1_CH1N output for this G474 target | CN10-26 | CN10-26, `UL`, R86; sheet labels an F302/PA7-PB15 alternative | Assembly/target option and whether R86 is populated are unknown. Do not select or configure this route. | **UNRESOLVED** for this target |
| Phase V high side | PA9, TIM1_CH2, AF6 | CN10-21 | CN10-21, `VH` / `TIM1_CH2`, R64 | UM1996 Table 7 lists high-side drive active-high. Reset/inverter response remains unmeasured. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Phase V low side | PB0, TIM1_CH2N, AF6 | CN7-34 | CN7-34, `VL` / `TIM1_CH2N`, R67 | UM1996 Table 7 lists low-side drive polarity active-low. Actual inactive level remains unverified. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Phase W high side | PA10, TIM1_CH3, AF6 | CN10-33 | CN10-33, `WH` / `TIM1_CH3`, R70 | UM1996 Table 7 lists high-side drive active-high. Reset/inverter response remains unmeasured. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Phase W low side | PB1, TIM1_CH3N, AF6 | CN10-24 | CN10-24, `WL` / `TIM1_CH3N`, R72 | UM1996 Table 7 lists low-side drive polarity active-low. Actual inactive level remains unverified. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Gate-driver enable / shutdown | No enable/shutdown GPIO, net, or pin shown on IHM sheet 1 | — | U20/U21/U22 are L6398 drivers; `TIM1_CHx` / `TIM1_CHxN` nets connect to `HIN` / `LIN` | Sheet 1 shows no separate shutdown pin. No independent gate-disable path is established by the schematic. MCU-unpowered input behavior remains unverified. | **SCHEMATIC_VERIFIED** absence of a separate pin/net; **UNRESOLVED** fail-safe behavior |
| Comparator output `CPOUT` | PA12 / `TIM1_ETR` candidate via sheet 3 | CN10-12 | Sheet 2 comparator U23 output `CPOUT`; sheet 3 route via R52 | UM1996 Table 7 documents active-low overcurrent feedback. The schematic routes it toward the MCU, not directly to an L6398 shutdown pin. `TIM1_ETR` is not itself proof of a TIM1 BREAK path. | **SCHEMATIC_VERIFIED** route; target protection behavior unresolved |
| Comparator / timer `BKIN` routes | MCU routes shown on sheet 3; exact selected G474 timer input is not established | CN10-13, CN10-14, CN10-28 (alternate routes listed) | Sheet 2 current comparators U24/U25/U26 drive the `BKIN` net; sheet 3 shows alternate MCU routes through R78/R73/R74 | No direct connection to L6398 `HIN`/`LIN` or a separate shutdown pin is shown. Active level, selected route, G474 BREAK mapping/configuration, and installed response remain unverified. | **SCHEMATIC_VERIFIED** candidate routes; **UNRESOLVED** as independent target protection |
| `J9` / VIN sensing jumper net | Not an MCU GPIO | CN7-24 | `J9` per UM1996 Table 3 | UM1996 warns that J9 must be open before J1 power; >12 V with J9 closed risks Nucleo damage. User reports checking jumper states, but the J9 position is not recorded here; do not assume it is open. | **SCHEMATIC_VERIFIED** function/warning; physical state user-reported, position undocumented |

### PWM interpretation and driver input bias

IHM schematic sheet 1 shows three L6398 gate drivers. Their `HIN` / `LIN`
control pins connect to the `TIM1_CHx` / `TIM1_CHxN` nets; no separate
enable/shutdown pin or explicit HIN/LIN bias resistor is shown. The six
10 kOhm resistors on that sheet are MOSFET gate-to-source resistors, not
L6398 HIN/LIN reset-bias components.

The L6398 datasheet (DocID18199 Rev 4, pp. 4–5) specifies `LIN` as active-low
and `HIN` as active-high. Its truth table shows the low-side output active
when `LIN` and `HIN` are both low, and both outputs off when `LIN` is high
and `HIN` is low. Thus the documented logic-off combination is `LIN=high`,
`HIN=low`; a low or undefined `LIN` cannot be accepted as a known gate-off
state. The schematic and user-reported resistance readings do not establish
that combination when the MCU is unpowered or during partial-power conditions.

Sheet 2 routes the current-protection comparator outputs to `CPOUT` and
`BKIN`; sheet 3 routes these signals toward MCU connections. No direct
comparator-to-L6398 shutdown path is shown. A candidate `TIM1_ETR` connection
does not establish that the selected G474 route invokes timer BREAK or
independently disables the driver outputs.

UM1996 Table 7 gives high-side active-high and low-side active-low SDK
parameters. These software settings do not establish the reset or power-loss
input state on this board. Timer outputs, main output enable (MOE), dead-time,
break polarity, and complementary waveforms are **not configured** in the
existing diagnostics.

#### User-reported unpowered resistance observations

The user reports the following bench measurements on 2026-12-01 with power
disconnected, using CN10 pin 20 as GND and CN7 pin 16 as +3V3 where noted:

| Driver | Pin 1 (`LIN`) to GND | Pin 1 (`LIN`) to +3V3 | Pin 2 (`HIN`) to GND |
|---|---:|---:|---:|
| U20 | ~88 kOhm | ~94 kOhm | ~78 kOhm |
| U21 | ~99 kOhm | ~94 kOhm | ~70 kOhm |
| U22 | ~94 kOhm | ~94 kOhm | ~70 kOhm |

These are user-reported resistance readings, not independently witnessed.
Instrument details, measurement polarity, and repeatability were not supplied.
Resistance readings do not establish powered logic levels, fitted bias values,
or gate-driver response, and may include paths through other circuitry. HIN to
+3V3 was not reported. The schematic review found no direct CPOUT/BKIN path
that disables U20/U21/U22; behavior with the MCU unpowered and the installed
board's response remain unverified. In particular, the readings do not show
that LIN remains high when the MCU is unpowered. No independent gate-disable
path is established by these measurements.

## Hall connector and analog feedback

| Function | STM32 GPIO / ADC pad | Nucleo Morpho contact | IHM08M1 contact / net | Electrical notes | Classification |
|---|---|---|---|---|---|
| Hall H1 / encoder A | PA15, GPIO input candidate | CN7-17 | CN7-17, `Encoder A / Hall H1`, R79; J3-1 `A+ / H1` | IHM sheet 2 shows the Hall conditioning network. Sensor output voltage, polarity, pull-up configuration, and DB42S03 compatibility are not verified. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Hall H2 / encoder B | PB3, GPIO input candidate | CN10-31 | CN10-31, `Encoder B / Hall H2`, R81; J3-2 `B+ / H2` | Same level and assembly qualifications as H1. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Hall H3 / encoder Z | PB10, GPIO input candidate | CN10-25 | CN10-25, `Encoder Z / Hall H3`, R84; J3-3 `Z+ / H3` | Same level and assembly qualifications as H1. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Hall sensor supply | Not an MCU GPIO | CN7-18, `Encoder/Hall PS voltage` | J3-4, +5 V per IHM sheet 2 / UM1996 §4.2.1 | UM1996 says +5 V and GND are provided for sensors; DB42S03 Hall supply rating/current and harness pinout are not verified. The exact MB1367 USB/ST-LINK source path to CN7-18 and reverse-current behavior are not traced in the M7 evidence. Do not connect or power the motor sensor on this evidence alone. | **SCHEMATIC_VERIFIED** source/contact; **BOARD_VERIFICATION_PENDING** |
| Hall sensor return | Ground | Ground plane / header ground | J3-5, GND per IHM sheet 2 | User reports checking installed-board route continuity; connector orientation and measurement record are not documented here. | **SCHEMATIC_VERIFIED** net; continuity user-reported, not independently reviewed |
| Hall pull-up selection | Not applicable | JP3 | IHM08M1 JP3 | UM1996 describes JP3 for sensors requiring external pull-up. User reports checking jumper states; exact JP3 position and pull-up rail/value are not recorded here. | **SCHEMATIC_VERIFIED** function; jumper state user-reported, electrical details pending |

### Hall input voltage and reset limits

ST STM32G474RE datasheet DS12288 Rev 6 Table 12 (PDF pp. 67–68) classifies
PA15 as `FT_f`, PB3 as `FT`, and PB10 as `TT_a`. For the G474RE LQFP64
package, the datasheet package pin numbers are PA15=51, PB3=56, PB10=39.
Tables 14–15 (PDF pp. 82–83) specify absolute-maximum and injection-current
limits; Table 17 (PDF p. 84) specifies operating input-voltage ranges:

| Pad | I/O structure | Operating input range | Absolute-maximum input range | Reset/debug note |
|---|---|---|---|---|
| PA15 / Hall H1 | FT_f | -0.3 V to min(min(VDD, VDDA) + 3.6 V, 5.5 V) | VSS - 0.3 V to min(VDD, VDDA) + 4.0 V | JTAG `JTDI`; internal pull-up after reset |
| PB3 / Hall H2 | FT | -0.3 V to min(min(VDD, VDDA) + 3.6 V, 5.5 V) | VSS - 0.3 V to min(VDD, VDDA) + 4.0 V | `JTDO-TRACESWO`; SWO conflicts with Hall use |
| PB10 / Hall H3 | TT_a | -0.3 V to VDD + 0.3 V | VSS - 0.3 V to 4.0 V | Floating input after reset unless configured; no reset pull specified |

The FT input ranges are datasheet operating limits under the stated supply
conditions; they do not prove the IHM08M1 circuit or DB42S03 output is
compatible. Absolute maximum is a stress limit, not a design target. For
FT/TT pins, the datasheet lists injected current of -5 mA to 0 mA per pin and
a total absolute injection-current limit of 25 mA; positive injection is not
supported. PA15 and PB3 are identified as JTAG/SW debug alternate-function
pins after reset; PA15 has the documented pull-up. The pin-table note says
other I/Os are floating inputs during and after reset unless otherwise
specified. PB10 is not a JTAG/SW debug conflict. Configure SWD rather than
full JTAG and leave SWO disabled when PB3 is used as Hall input.

IHM schematic version 3 sheet 2 depicts R30/R31/R32 as 1.8 kOhm series
resistors, D2/D3/D4 as Schottky clamps between Hall nets and 3V3, R27/R28/R29
as 10 kOhm pull-ups to 3V3 selected by JP3, and C20/C21/C22 as 10 pF
capacitors to ground. R33/R34/R35 are 4.7 kOhm N.M.; sheet 3 depicts R79/R81/
R84 as 0-ohm links to the Nucleo nets. These are schematic values, not a
verified installed-board BOM or voltage measurement. Actual clamp behavior,
non-bridge component population, power sequencing, motor output topology,
and voltage at each MCU pad remain **BOARD_VERIFICATION_PENDING** or
**UNRESOLVED**. In particular, never infer from the diagram alone that PB10
is protected against a 5 V Hall signal or partial-power injection.

| Function | STM32 GPIO / ADC pad | Nucleo Morpho contact | IHM08M1 contact / net | Electrical notes | Classification |
|---|---|---|---|---|---|
| Phase A current feedback | PA0, ADC-capable pad | CN7-28 | CN7-28, `Curr_fdbk_PhA`, R47; sheet 3 `Curr_fdbk1` | Three-shunt amplifier route shown. ADC scale, offset, sign, selected topology, and exact ADC instance/channel require target configuration and verification. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Phase B current feedback | PC1, ADC-capable pad | CN7-36 | CN7-36, `Curr_fdbk_PhB`, R48; sheet 3 `Curr_fdbk2` | Same current-sense qualifications as Phase A. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Phase C current feedback | PC0, ADC-capable pad | CN7-38 | CN7-38, `Curr_fdbk_PhC`, R50; sheet 3 `Curr_fdbk3` | Same current-sense qualifications as Phase A. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| DC-link voltage sense | PA1, ADC-capable pad | CN7-30 | CN7-30, `VBUS_sensing`, R51; sheet 3 `VBUS` | UM1996 gives a resistor-divider configuration with an approximately 19:1 divider. Actual component population, ADC range, and voltage calibration are unverified. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |
| Power-stage temperature | PC2, ADC-capable pad | CN7-35 | CN7-35, `Temperature feedback`, R54; sheet 3 `Temperature feedback` | Schematic shows an NTC sensing path; curve, calibration, and installed-board result are unverified. | **SCHEMATIC_VERIFIED** route; **BOARD_VERIFICATION_PENDING** |

The Hall connector pin order above follows the five contacts drawn in IHM
schematic sheet 2. The user reports checking route continuity and jumper
states, but connector orientation/pin-1 marking, exact JP3 position,
signal-voltage range, and sensor-to-motor harness details are not recorded
here or independently verified. Although the IHM08M1 conditions signals for
its MCU interface, this does not establish that the DB42S03 Hall outputs or
its sensor supply are electrically compatible.

## Reset, boot, halt, and power-loss analysis

This is a schematic/software analysis, not a measured fail-safe result.

| Condition | Known from firmware / schematic | Remaining safety uncertainty |
|---|---|---|
| MCU reset and boot ROM | Existing diagnostics configures only PA5 and PA2. IHM schematic shows 10 kOhm components in the six driver-input networks. | Actual fitted bias network, signal idle levels at L6398 pins, board revision applicability, and gate response are unmeasured. |
| Application startup before GPIO init | PWM and gate-driver pins are not touched by this diagnostic. | MCU pins are not driven by the application before `main`; external bias and inverter behavior are not physically proven. |
| Debugger halt | No motor timer or driver control is configured in this image. A future halt may leave timer/GPIO state as last programmed. | No independent hardware inhibit is identified. |
| Firmware crash / unhandled exception | Startup `Default_Handler` loops; it does not force peripheral outputs safe. | Any future enabled timer state may persist. Fault shutdown and gate response are not established. |
| Watchdog reset / MCU brownout | No watchdog-based hardware shutdown or reset sequencing is configured by diagnostics. | Reset GPIO behavior, bias path and behavior while inverter logic remains powered are not measured. |
| MCU power loss while inverter logic remains powered | The schematic's input-bias resistors may pull PWM inputs to a default state if fitted and connected as drawn. | This is not a dedicated inhibit; grounding/common-reference and partial-power behavior remain unverified. No independent gate-disable path is evident. |
| Inverter logic supply removed while MCU powered | Not exercised. | Back-powering through signal pins, absolute-maximum exposure, and driver response are unknown. |

**Safety conclusion:** The current diagnostics image does not configure motor
PWM, timer BREAK, current/voltage ADCs, Hall inputs, or gate-driver signals.
This supports the software claim that the image itself does not intentionally
generate motor PWM; it does **not** prove the inverter is electrically safe
under reset, debugger halt, firmware failure, or partial power. No independent
gate-disable path is identified in the reviewed IHM schematic. G1 remains
**HOLD**.

## Safe initialization and next test

No firmware pin-initialization changes are proposed until the board revision
and physical configuration are verified. The next safe activity is a
**written, qualified, logic-only verification procedure** with the motor DC
bus disconnected and stored energy discharged. Before any such test, identify
the exact installed-board revision and solder-bridge/jumper configuration,
verify the input-bias path and MCU-side break wiring against the actual board,
and have a qualified reviewer approve the measurement method and instruments.
Do not probe or change hardware under power without that approval. Keep the
Jesverty supply disconnected, do not flash firmware, and do not enable gate
drivers or PWM.

Proposed sequence, not executed or independently authorized:

1. With all supplies disconnected and stored energy discharged, document the
   installed board markings and compare the visible assembly options against
   the applicable schematic. Do not move jumpers or solder bridges.
2. Only under an approved written procedure, perform unpowered continuity
   checks from the identified Morpho contacts to the documented signal nets.
   Stop if the board does not match the schematic or any route is ambiguous.
3. If the qualified reviewer approves a logic-only check, use the existing
   diagnostic image with the Nucleo powered only by its approved USB/ST-LINK
   arrangement, inverter DC bus disconnected, and Hall harness left in its
   documented as-found state. The Hall harness was previously reported
   connected; its current state is unknown. Any test that requires
   disconnecting it needs separate approval and an all-power-off procedure.
   Observe only the already-used diagnostic outputs (PA5 LED and PA2 UART);
   do not infer gate-driver safety from this check.
4. Do not proceed to powered inverter or gate-input testing until an
   independent hardware inhibit and its safe procedure have been established
   and separately approved.

After review, target-specific initialization may only be considered if a
verified independent hardware inhibit exists. Preload known inactive output
levels before changing pin modes; keep timer channels and MOE disabled; and
configure any verified fault/BREAK path before future PWM work. Host tests can
check software invariants but cannot validate electrical fail-safe behavior.

## Diagnostics image record

The existing target-specific diagnostics firmware at
`firmware/target/stm32g474re/diagnostics/` uses PA5 for heartbeat and PA2 for
USART2 TX. It does not configure Hall, ADC, gate-driver, timer, or motor PWM
pins, and remains separate from the portable C++ motor-control library.

Prior approved test record (2026-11-27): diagnostics ELF built (1,636 bytes
text, no undefined symbols), was flashed with user approval, UART heartbeat
was observed at 115200 baud, and ST-LINK ODR samples showed PA5 toggling. The
LED was not visually inspected; PA5-to-LD2 mapping on the stacked assembly
and gate-off behavior remain unverified. No motor power was applied during
that test. This historical record is not authorization to flash again.

## Open blockers

- Obtain ST confirmation or a matching revision drawing that explicitly ties
  IHM schematic version 3 to MB1191-C01 Rev C.
- Inspect the installed board marking, fitted solder bridges, JP3, and all
  relevant board options without changing them.
- Verify L6398 input bias/idle behavior and establish an independent
  gate-disable path; none is shown as a dedicated shutdown input/net in the
  reviewed schematic.
- Resolve the alternate Phase U low-side route and all `BKIN`/`TIM1_ETR`
  connector/assembly options for STM32G474RE.
- Confirm DB42S03 Hall supply and output electrical specifications against
  motor-specific manufacturer documentation; verify harness pinout.
- Determine ADC channels/scaling and validate analog ranges only under an
  approved safe procedure.
- Keep all jumpers unchanged; in particular, actual J9 position remains
  unverified. UM1996 warns that J9 must be open before applying J1 power and
  that >12 V with J9 closed risks Nucleo damage.
- Complete G0/G1 evidence in [safety_checklist.md](safety_checklist.md).
