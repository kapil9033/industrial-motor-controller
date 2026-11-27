# Gate-driver control and protection review checklist

**Status: HOLD — schematic review and electrical verification are incomplete.**

This checklist is a record of required evidence, not authorization to apply
motor power, enable the inverter, or run PWM. Do not change jumpers or wiring
as part of this review. Keep the Jesverty supply disconnected. No short-circuit
test is requested or permitted by this checklist.

## A. Source documents and exact hardware

- [ ] Obtain the official NUCLEO-G474RE MB1367-G474RE-D01 schematic/revision
      and current user manual.
- [x] Record user-reported X-NUCLEO-IHM08M1 identifier MB1191-C01 / Rev C
      (reported as current production revision; physical marking not
      independently reviewed here).
- [ ] Obtain the official schematic and UM1996 documentation matching
      MB1191-C01 / Rev C.
- [ ] Confirm STM32G474RE package/ordering code from a reliable board record.
- [ ] Record document IDs, revisions, page numbers, and schematic net names in
      `firmware_pin_mapping.md`.
- [ ] Trace shield/morpho header pins end-to-end from MCU pad to inverter net;
      do not infer mappings from another Nucleo model or example project.

## B. Complete pin and logic-level map

- [ ] Record each phase's high-side and low-side PWM MCU pad, timer/channel,
      alternate function, Nucleo header contact, IHM08M1 connector/contact,
      receiver net, polarity, and inactive level.
- [ ] Record gate-enable/shutdown and any hardware inhibit path, including
      driver pin, asserted polarity, external pull-up/down, and behavior if the
      MCU is unpowered.
- [ ] Record driver fault outputs and timer BREAK/comparator paths, including
      active level, filtering, latching, propagation path, and reset behavior.
- [ ] Record Hall H1/H2/H3 contacts, MCU pads, logic voltage, pull-ups, idle
      levels, and whether Hall power is sourced by the inverter.
- [ ] Record current-sense shunt amplifier nets, ADC channels, analog range,
      offset, and protection behavior.
- [ ] Record DC-link divider net, ADC channel, scale, and allowed range.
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
