# M11 STM32G474 inverter protection review

**Build/review only. G1 HOLD. Keep Jesverty disconnected.** The motor-run
target currently compiles with `M55_ENABLE_MOTOR_OUTPUT=1`; its PWM adapter
can set MOE when called. Its current main leaves PWM settings unset, has no
target START-command source, and defaults to no start request, but this is not
a compile-time output lock. Do not flash or execute it. The adapter configures
TIM1 and phase GPIO during initialization while leaving MOE clear; no motor
power or gate test is authorized.

## Manufacturer evidence and remaining assembly checks

The following chain uses the [IHM08M1 version 3 schematic][ihm], the
[MB1367-G474RE-D01 schematic][nucleo], [UM2505 Morpho pinout][morpho]
and [DS12288 Table 13][ds].
The version 3 drawing does not identify MB1191-C01 Rev C. Verify
continuity, populated links and alternate routes on the installed assembly
before using this as a board configuration.

| Phase | HIN, active high | LIN, active low |
| --- | --- | --- |
| U (U22) | CN10-23 / PA8 / TIM1_CH1 AF6 | CN10-15 / PA7 / TIM1_CH1N AF6 |
| V (U20) | CN10-21 / PA9 / TIM1_CH2 AF6 | CN7-34 / PB0 / TIM1_CH2N AF6 |
| W (U21) | CN10-33 / PA10 / TIM1_CH3 AF6 | CN10-24 / PB1 / TIM1_CH3N AF6 |

The alternate U-low connector option at PB15 cannot substitute for CH1N on
the G474. DS12288 lists TIM1_CH3N there. The six primary pads are non-driving
at GPIO reset (analog mode, no internal pulls, no timer AF). The schematic
shows series resistors and 10 kΩ components in the driver stages. The
review does not establish a pull-down on every HIN and a pull-up on every
LIN. Confirm the location and rail of each fitted bias resistor at the
driver input, and check both input levels and behavior with either supply
missing. A GPIO reset state or a floating input cannot demonstrate a
valid driver-off state.

The [L6398 datasheet, Tables 1, 2 and 7][l6398] specifies HIN active high
and LIN active low. The intended off command is HIN low, LIN high. Two
logic lows request low-side conduction and two highs request high-side
conduction. The contradictory on commands are interlocked, but use the
intentional off command for the disable policy. Table 7 specifies a low
threshold down to 0.8 V and a high threshold up to 2.25 V. Use explicit
margin below and above these values at the driver pins under rated conditions.
The specified input bias currents are distinct from the board resistor
network. Internal UVLO and interlocking are driver protections and have no
external shutdown command pin.

## Additional user-reported data (not qualification evidence)

With the NUCLEO-G474RE RESET button held, a multimeter reading at the
IHM08M1 connector points (reported as CN10) showed HIN PA8/PA9/PA10 at
0.0–0.2 V and LIN PA7/PB0/PB1 at approximately 3.3 V. The NUCLEO was powered
by USB only, the Hall sensor was connected, and no external power was applied.
These readings are consistent with the intended inactive logic levels at the
measured connector points during asserted reset. They do not establish the
levels at the L6398 inputs after the board's intervening circuitry. The
reported CN10 location for PB0 also needs confirmation: the route table maps
PB0 to CN7-34. A multimeter reading does not cover reset transitions, startup,
brownout, partial-power conditions or fault response.

The following in-circuit resistance readings were supplied for the driver
inputs. Measurement conditions and method were not recorded:

| Driver | LIN to GND | LIN to 3.3 V | HIN to GND |
| --- | ---: | ---: | ---: |
| U20 | 88 kΩ | 94 kΩ | 78 kΩ |
| U21 | 99 kΩ | 94 kΩ | 70 kΩ |
| U22 | 94 kΩ | 94 kΩ | 70 kΩ |

These resistance readings do not establish valid logic voltages during reset,
startup, brownout or partial power, and do not demonstrate the intended
inactive state (HIN low, LIN high) at the driver pins. The off-state and
independent hardware-inhibit/BREAK behavior therefore remain unverified.

## User-reported bench checks — record entered 2026-12-07

These are operator reports, not independently reviewed measurements or G1
sign-offs. The user confirms that the testbench hardware setup has not changed
since these checks and considers the reported verifications valid for the
current setup regardless of the record date. Individual inspection dates were
not supplied; 2026-12-07 is the record-entry date, not a validity cutoff.

| Check | Reported status | Scope still unknown |
| --- | --- | --- |
| J1 wiring and insulation | Checked/addressed | Exact findings, corrective work, method and evidence were not supplied. |
| J9 | Confirmed OPEN | This does not establish driver supply state or gate-off behavior. |
| JP1, JP2, JP3, J5 and J6 | Checked | Individual positions were not supplied; no route or protection qualification follows from the checks alone. |
| DB42S03 motor and L6398/IHM08M1 ratings | Reviewed against manufacturer datasheets | The review does not define verified operating current, duty, thermal limits, or protection thresholds for the installed assembly. |

The user has also reported physical Hall/phase mapping verification and
confirms it remains valid for the unchanged setup. Its detailed measurement
record is not in this repository. None of these reports closes a complete M55
sign-off item or releases G1.

The previously read `tim1_bkin_idle_test` register state reported HSI16,
`PSC=0` and `ARR=799`, corresponding nominally to 20 kHz (50 µs); this verifies
that diagnostic's clock selection and timer divisors, not oscillator accuracy
or the M55 target. The separate M55 source scaffold selects HSI16 with APB2
`/1`, `PSC=0`, `ARR=799`, and default `DTG=32` (nominal 2.0 µs at CKD `/1`).
That deadtime is an unqualified software candidate, not an approved switching
configuration. The reported L6398 input polarity and nominal 320 ns internal
dead time (225–415 ns specified range) are datasheet properties, not a
measurement of the assembled switching path.

USB-powered manual shaft rotation has reportedly observed Hall codes
6 → 2 → 3 → 1 → 5 → 4 forward and 6 → 4 → 5 → 1 → 3 → 2 reverse. No
powered phase-excitation measurements or Hall-to-phase gate patterns have
been recorded. This confirms Hall ordering only; it does not supply the
commutation table required to drive the motor.

## Fault routing and TIM1 review

- The IHM conditioning circuit compares sensed current against CURRENT REF.
  [UM1996 §4.1.2 and Table 7][um] describe an active-low overcurrent indication.
  CPOUT is shown through R52 to CN10-12/PA12. PA12 offers TIM1_ETR, not TIM1
  BKIN or BKIN2, and is listed as COMP2_OUT, not a comparator input.
  The sheet also shows BKIN options at CN10-13/PA6, CN10-14/PA11 and
  CN10-28/PB14. PA6 AF6 is a TIM1_BKIN candidate. PA11 AF12 is a
  TIM1_BKIN2 candidate. PB14 does not offer TIM1 BREAK. Treat the CPOUT
  and BKIN schematics as routing evidence. Verify the actual populated
  path, polarity, idle voltage, source drive and fault behavior before
  selecting either input.
- DS12288 Table 12 lists COMP3_INP on PA0 and PC1 and COMP3_INM on PC0.
  These pads are already candidate phase feedback routes (PA0/PC1/PC0 on
  CN7-28/36/38). An internal COMP3 threshold path is a separate option
  requiring an analog voltage, reference, polarity and pin-use review.
  RM0440 describes internal comparator routing to TIM1 through AF1/AF2.
  M11 makes no comparator selection and leaves both BREAK paths disabled.
- A future TIM1 review must pair CH1/1N, CH2/2N and CH3/3N, with pin-level
  polarity selected for HIN active high and LIN active low. Verify the
  physical waveforms rather than assuming timer complement implies the
  correct driver command. Derive dead time from timer clock and DTG encoding,
  driver propagation, driver internal dead time and measured switch turn-off
  with margin. No dead-time value is selected for M11.
- Review CCxP/CCxNP, OISx/OISxN and OSSI/OSSR together against the RM0440
  output-state tables. Compare release-to-external-bias behavior with
  timer-driven inactive levels and verify HIN low/LIN high at the driver
  inputs for each approved off condition. Use measured fault level and
  latency to select source, inversion, filtering and BKE/BK2E. Keep AOE
  cleared to prevent update-event restart. BREAK can clear MOE in hardware
  without a software ISR after correct setup. It still depends on the MCU
  timer, its configuration and the pad-to-driver path. [RM0440 §29][rm]

### Independent gate-disable assessment

The reviewed stock schematic shows no independent, externally commanded
gate-disable path. CPOUT feeds the MCU routing and the L6398 has no
dedicated inhibit pin. For engineering review, propose a hardware-latched
six-channel interposer that isolates the MCU commands and forces HIN low
and LIN high on all three drivers when permission is absent. Use
driver-side fail-off bias, a supervised supply and a default-deny latch
driven directly by an external overcurrent comparator and hardwired stop.
Require local manual reset with healthy inputs and analyze loss of either
rail, backfeed, stuck signals, latch or interposer faults and propagation
delay. Validate independence with the MCU held in reset before considering
energized operation. This is a design proposal, not an installed control
or a functional safety claim.

## M55 motor-output enable sign-offs

The target is not build-locked: CMake defines `M55_ENABLE_MOTOR_OUTPUT=1`,
and the adapter's `apply()` path can set MOE. The present `main.cpp` does not
set PWM duty or request a start, but that runtime state is not a hard compile
barrier. Keep G1 HOLD; do not flash or execute the target. Do not authorize
output until every item below has signed evidence and separate test
authorization. The current-limited bench supply does not replace hardware
overcurrent protection.

- [ ] **Exact board revision and signal routes:** Obtain matching
  MB1191-C01 Rev C schematics/layout and assembly/BOM evidence. Trace the
  fitted PA6/CN10-13 route through U23, C12 and R73/R74/R78/R80 to the actual
  TIM1 BKIN input; identify populated links, alternate routes, and the BKIN
  source's output type, drive capability, active level, and idle bias. Verify
  the STM32G474RE package AF and board route against the installed assembly.
  Until then, BKIN remains unqualified and no assertion test is authorized.
- [ ] **Driver-side safe-off behavior:** With the power stage unpowered, verify
  the exact HIN/LIN routes and fitted bias components at each L6398 input.
  Measure HIN-low/LIN-high margins through reset, startup, reset release,
  brownout, and either-supply-missing conditions. Establish the L6398 supply
  rail and undervoltage behavior without assuming J9/JP1/JP2 state proves it.
- [ ] **Independent inhibit and fault path:** Implement and independently
  review the proposed six-channel gate-disable/interposer or an equivalent
  hardware inhibit. Demonstrate default-off behavior with the MCU reset,
  loss of either supply, disconnected control signals, and a latched fault.
  Verify current-fault source, polarity, threshold, propagation latency,
  TIM1 BKIN path, BIF/MOE behavior, and no automatic restart with `AOE=0`.
  Break-route checks and any intentional assertion/fault injection require
  their own explicit approval after the route is documented.
- [ ] **Current measurement and protection:** Document shunt and ADC routes,
  calibrate current measurement, validate comparator/ADC thresholds and
  hardware trip latency, and establish a verified peak/continuous current
  limit below the motor, inverter, wiring, and supply ratings. Demonstrate
  that the independent trip acts faster than the permitted fault energy.
- [ ] **Hall and phase mapping:** Confirm DB42S03 Hall supply, output type,
  logic levels, and valid six-state sequence. The user reports physical U/V/W
  phase correspondence verification; record its method and evidence and
  independently review it against authoritative motor/board data. Record
  reverse behavior and all six expected gate patterns. The report and current
  profile table do not qualify the driver-side gate patterns or release G1.
- [ ] **Timer, polarity, and deadtime:** Verify the actual clock tree and
  TIM1 input clock in the built target. Review complementary output polarity,
  idle/off-state settings, break filtering, and DTG encoding against the exact
  MCU and driver. Derive and validate deadtime from the actual power devices,
  driver propagation and turn-off delays; verify six driver-side waveforms
  with suitable instrumentation before any bus-powered test. `DTG=32` /
  nominal 2.0 µs is only the current software candidate.
- [ ] **Bench and operator controls:** Approve supply voltage/current limits,
  bus discharge and regeneration handling, mechanical restraint/guarding,
  instrumentation, emergency stop, operator roles, and explicit abort
  criteria. Document the required staged test sequence and verify stop/reset
  behavior without motor-bus power first.
- [ ] **Release and authorization:** Review the exact source revision, build
  flags, ELF/disassembly, and all evidence above. Obtain separate explicit
  approval before flashing and again before any MOE-enabled, gate-active, or
  motor-bus-powered test. No approval is implied by completion of a passive
  check or a software build.

## Build and inspect

From the repository root, with complete Arm GNU Toolchain 15.2.Rel1 first
on PATH:

```sh
arm-none-eabi-g++ --version
cmake -S firmware/target/stm32g474re/inverter_protection \
  -B build/stm32g474re-inverter-protection
cmake --build build/stm32g474re-inverter-protection --parallel
arm-none-eabi-nm -u build/stm32g474re-inverter-protection/*.elf
arm-none-eabi-objdump -d build/stm32g474re-inverter-protection/*.elf
```

The map should link only the startup and protection entry point objects.
Disassembly should show only RCC TIM1 reset/clock selection and zero writes
to the five TIM1 registers, apart from startup RAM setup. There should be
no GPIO, COMP or PWM setup. No flash action is part of this build.

## Next bench step, passive USB-only reset capture

Keep the current M9 image and existing wiring/jumpers. With separate bench
approval, Jesverty physically disconnected and no external stimulus, use
verified accessible test points and high-impedance probes. With USB
unplugged, position the probes and confirm ground reference. Capture local
3V3, J1 DC bus and driver VCC during USB insertion, and scope each of the
six driver-side control inputs over USB insertion and NRST assertion/release
using repeated acquisitions if needed. Record CPOUT at CN10-12 and the
candidate BKIN contact levels passively when accessible. Stop if the test
points cannot be positively identified and contacted safely.

Acceptance for this screening step is that the DC bus and driver VCC stay
at ground within ±0.10 V with measurement uncertainty included, and all
six control inputs show no reset-correlated pulses that cross the L6398
input thresholds. Record minimum and maximum voltages and any floating
levels. When evaluating the static bias against the intended off command,
require HIN below 0.8 V and LIN above 2.25 V with measurement uncertainty
included. Any undefined bias, unmeasurable point or threshold crossing
leaves the corresponding check open. Record idle CPOUT/BKIN voltages only.
USB-only observations cannot verify a powered driver, assert a fault, or
clear G1. Any M11 flash and register readback require separate approval.

[ihm]: https://www.st.com/resource/en/schematic_pack/x-nucleo-ihm08m1_schematic.pdf
[nucleo]: https://www.st.com/resource/en/schematic_pack/mb1367-g474re-d01-schematic.pdf
[morpho]: https://www.st.com/resource/en/user_manual/um2505-stm32g4-nucleo64-boards-mb1367-stmicroelectronics.pdf
[ds]: https://www.st.com/resource/en/datasheet/stm32g474re.pdf
[l6398]: https://www.st.com/resource/en/datasheet/l6398.pdf
[um]: https://www.st.com/resource/en/user_manual/um1996-getting-started-with-xnucleoihm08m1-lowvoltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
[rm]: https://www.st.com/resource/en/reference_manual/dm00355726-stm32g4-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
