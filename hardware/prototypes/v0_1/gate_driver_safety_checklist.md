# Gate-driver control and protection review checklist

**Status: HOLD — schematic review and electrical verification are incomplete.**

This checklist is a record of required evidence, not authorization to apply
motor power, enable the inverter, or run PWM. Do not change jumpers or wiring
as part of this review. Keep the Jesverty supply disconnected. No short-circuit
test is requested or permitted by this checklist.

## A. Source documents and exact hardware

- [x] Obtain and inspect the official NUCLEO-G474RE
      MB1367-G474RE-D01 schematic. It identifies MB1367, G474RE, Revision D
      01, dated 26-Sep-2025.
- [x] Record user-confirmed physical X-NUCLEO-IHM08M1 marking
      MB1191-C01 / Rev C (user visually inspected the board label on
      2026-12-01; current-production status remains user-reported).
- [x] Obtain and inspect the official X-NUCLEO-IHM08M1 version 3 schematic
      and UM1996 Rev 4.
- [ ] Establish that schematic version 3 applies to the installed
      MB1191-C01 / Rev C; the physical label confirms board identity, but the
      schematic does not identify this board revision.
- [ ] Confirm STM32G474RE package/ordering code from a reliable board record.
- [x] Record inspected document IDs, revisions, pages, and schematic net
      names in `firmware_pin_mapping.md` and `references.md`.
- [x] Trace the schematic routes for phase PWM, Hall, CPOUT, current, bus
      voltage, and temperature signals through the Morpho contacts.
- [ ] Verify those routes against the installed boards, connector continuity,
      fitted solder bridges, and jumper state; do not infer from a compatible
      board or example project.

### M3 schematic review outcome

- The six phase-control schematic routes are documented in
  `firmware_pin_mapping.md`. The U-low-side alternative on CN10-26 and the
  selected board option remain unresolved; do not configure that alternative.
- Hall H1/H2/H3 are assigned to PA15/PB3/PB10 through CN7-17/CN10-31/CN10-25.
  The IHM08M1 provides a +5 V Hall supply; DB42S03 sensor compatibility and
  installed JP3 state are not verified.
- Current feedback is traced to PA0/PC1/PC0; bus voltage to PA1; temperature
  to PC2. ADC channel configuration, scaling, and actual board readings remain
  pending.
- CPOUT is an active-low overcurrent feedback signal per UM1996 Table 7.
  BKIN routes and TIM1_ETR labeling require resolution for the G474 target;
  neither is evidence of an independent gate-disable path.
- The reviewed L6398 schematic shows no separate shutdown/enable input.
  Schematic input-bias resistors do not establish measured fail-safe behavior.
- No independent gate-disable path was identified. G1 remains **HOLD**.

## B. Complete pin and logic-level map

- [x] Record schematic assignments for each phase's high-side and low-side PWM
      MCU pad, timer/channel, alternate function, Nucleo header contact,
      IHM08M1 connector/contact, receiver net, and documented polarity.
      Board-level inactive levels remain unverified.
- [ ] Record gate-enable/shutdown and any hardware inhibit path, including
      driver pin, asserted polarity, external pull-up/down, and behavior if the
      MCU is unpowered.
- [x] Record schematic fault outputs and timer BREAK/comparator contacts.
      Exact selected G474 route, filtering/latching, and physical response
      remain unresolved.
- [x] Record schematic Hall contacts/MCU pads and identify the documented +5 V
      sensor supply. Logic levels, pull-ups, idle levels and DB42S03
      compatibility remain unverified.
- [x] Record current-sense shunt amplifier nets and candidate ADC pads.
      ADC channels, analog range, offset, and protection behavior remain
      unverified.
- [x] Record DC-link divider net and candidate ADC pad. ADC channel,
      calibration, and allowed operating range remain unverified.
- [ ] Check every signal against STM32 absolute maximum and injection-current
      limits and any level-shifter or series-resistor network.

## C. Fail-safe state audit

For each PWM input, enable/inhibit input, fault input, and analog signal,
record the electrical state in all rows below. “Firmware will initialize it”
is not evidence of a safe reset state.

| Condition | MCU pad mode/level | External bias | Gate-driver response | Evidence / reviewer |
|---|---|---|---|---|
| Power-on reset / boot ROM | TBD | TBD | TBD | TBD |
| Application startup before GPIO init | TBD | TBD | TBD | TBD |
| Normal diagnostics idle | TBD | TBD | TBD | TBD |
| Debugger halt at arbitrary instruction | TBD | TBD | TBD | TBD |
| HardFault / unhandled exception | TBD | TBD | TBD | TBD |
| Watchdog reset | TBD | TBD | TBD | TBD |
| MCU brownout or power removed while inverter logic remains powered | TBD | TBD | TBD | TBD |
| Inverter logic supply removed while MCU remains powered | TBD | TBD | TBD | TBD |

- [ ] Identify at least one independent hardware gate-disable path that does
      not depend on executing MCU firmware. If none exists, stop and obtain a
      reviewed hardware mitigation before proceeding.
- [ ] Confirm timer BREAK is supplemental and does not replace the independent
      gate-disable path.
- [ ] Review reset, boot, debugger, fault, and supply sequencing with a
      qualified reviewer using the exact schematics.
- [ ] Confirm no test can energize motor phases or cause motion.

## D. Safe test planning (not execution authorization)

- [ ] Define a written, qualified, logic-only test procedure with the
      inverter DC bus disconnected and stored energy discharged.
- [ ] Identify approved instruments, probe ratings, grounding/isolation,
      measurement points, operator, and physical stop conditions.
- [ ] Keep all motor PWM outputs disabled and gate inhibit asserted for any
      initial firmware test.
- [ ] Verify the independent inhibit and fault/BREAK response using only the
      approved procedure; no short-circuit or destructive fault injection.
- [ ] Record measured logic levels and timing, firmware hash, board revisions,
      instrument IDs, reviewer, date, and result.
- [ ] Keep G1 at **HOLD** until all required evidence is reviewed and accepted.

## E. Firmware prerequisites after mapping approval

- [ ] Implement a target-specific safe-state initializer using verified
      polarity and pin mapping; keep it separate from portable motor-control
      code.
- [ ] Set output data latches to verified inactive values before selecting
      output/alternate-function modes.
- [ ] Keep timer channels and advanced-timer main output enable disabled until
      a separately approved milestone.
- [ ] Configure/latch hardware fault and BREAK behavior before any future PWM
      configuration; verify its electrical effect independently.
- [ ] Ensure fault, reset, debugger halt, and watchdog paths cannot silently
      resume an enabled state.
- [ ] Add host tests for software state-machine invariants; do not treat them
      as electrical safety verification.
