# M11 STM32G474 inverter protection review

**Build only. G1 HOLD.** Keep Jesverty disconnected. This target is separate
from the M9 Hall diagnostics. The host drive state machine has no connection
to MCU output controls. Reset startup calls the target entry point, which
resets TIM1, enables its bus clock for readback and clears CR1, CCER, BDTR,
AF1 and AF2. GPIO, comparators, DMA and interrupts are untouched. There is no
path to activate the timer counter or outputs or to recover automatically.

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
