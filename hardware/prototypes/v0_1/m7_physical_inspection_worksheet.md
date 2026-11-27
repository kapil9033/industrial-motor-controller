# M7 — Physical Hall interface verification worksheet

**Preparation only — no inspection, measurement, connection change, or
power-up is authorized by this worksheet. G1 remains HOLD.** Jesverty remains
disconnected. Do not enable PWM/gate drive, flash firmware, or rotate the
motor. Do not move jumpers, unplug the Hall harness, adjust J1 wiring, or
probe a connector without separate explicit approval.

## Hardware identity and evidence boundary

- MCU board: NUCLEO-G474RE, MB1367-G474RE-D01. Board identity has been
  reported from its physical marking; no new observation was made for M7.
- Inverter: X-NUCLEO-IHM08M1, MB1191-C01 Rev C. This is user-confirmed board
  identity. The reviewed ST expansion-board schematic is labeled version 3
  and does not identify MB1191-C01 / Rev C. Applicability to that revision and
  fitted component options remain unverified.
- Motor: Nanotec DB42S03. The drawing labels Hall harness functions, but the
  permitted Hall supply range and electrical output specifications have not
  been established.
- Prior evidence says the Hall harness was connected to J3; its present state
  is unknown. Treat it as possibly connected. Do not disconnect or disturb it.

`UNKNOWN` is the starting state for every physical item below. No row may be
marked `PASS` based only on a schematic, previous photograph, remembered
configuration, or this prepared procedure. Record direct observation, source,
date/time, and operator. Any unclear marking or unsafe access means stop and
leave the row `UNKNOWN`.

## Unpowered inspection worksheet

This visual worksheet is not an instruction to handle the stack. The operator
must first have separate approval for an unpowered inspection, confirm all
sources are disconnected, and follow an approved discharge/verification
procedure. Do not use continuity or resistance mode until that procedure and
the meter setup are approved.

| Item | Expected / inspect for | Observed evidence (fill in; do not infer) | Result | Date / operator |
|---|---|---|---|---|
| Power state | Jesverty physically disconnected; no battery or other source; USB state recorded; stored-energy handling governed by approved procedure | Not observed for M7 | UNKNOWN | — |
| Board IDs | Photograph board silkscreen/labels for MB1367-G474RE-D01 and MB1191-C01 Rev C without moving stack or cables | User-confirmed identity only; no M7 observation | UNKNOWN | — |
| J9 | Positively identify J9 from exact-board marking; record installed/open/closed state and photo. Do not move it. UM1996 warns against J1 input above 12 V with J9 closed. | Not observed for M7 | UNKNOWN | — |
| JP3 | Positively identify JP3 and record installed/open/closed state and photo. Do not move it. It selects Hall/encoder pull-ups in the documented IHM circuit. | Not observed for M7 | UNKNOWN | — |
| J1 cabling | Verify cable terminations, insulation, strain relief, PCB `+VIN`/`GND` correspondence and polarity. No adjustment or electrical check without separate approval. | User reports cabling issue resolved. Photos were reviewed externally but are not available in this workspace; no photographic verification is claimed. | USER_REPORTED_RESOLVED; physical/electrical verification pending | 2026-11-27 |
| J3 physical orientation | Record connector key, pin-1 indicator, silkscreen, viewing direction, and schematic-contact mapping. Do not infer orientation from wire colors or plug fit. | Contact sequence in schematic only; physical orientation not verified | UNKNOWN | — |
| Hall harness as found | Record whether a plug is visibly seated at J3 and cable routing without tugging, unplugging, back-probing, or disturbing it. | Previously reported connected; current state unknown—treat as possibly connected | UNKNOWN | — |
| Safe meter access | Identify a labelled, exposed test point/contact for J3 +5V and GND that can be contacted without slipping, bridging adjacent contacts, or back-probing an occupied plug. Include a close photo and probe-clearance assessment. | No point validated | UNKNOWN | — |
| Motor mount / shaft | Record whether motor is mechanically secured and whether shaft/rotor can move freely. Do not turn the shaft for this worksheet. | Not observed for M7 | UNKNOWN | — |
| Nucleo USB/power selection | Record MB1367 JP5 (PWR) source selection and other relevant bridges from exact board documentation; do not change them. Record USB connector/source state. JP6 (IDD) is an IDD measurement link, not the USB source selector. | Not observed for M7 | UNKNOWN | — |
| Board stack / clearance | Record stack alignment, support on a nonconductive surface, exposed contacts, and whether a probe can contact the named point without contacting neighboring circuitry. Do not reseat boards. | Not observed for M7 | UNKNOWN | — |

### Observation acceptance

- Mark `PASS` only for the specific physical observation requested, with
  evidence attached and an identified observer/date. A visual observation
  cannot certify electrical continuity, voltage, or fail-safe behavior.
- Mark `FAIL` only when evidence directly contradicts the expected condition;
  document the observation and do not correct it during this inspection.
- Keep `UNKNOWN` for missing, ambiguous, inaccessible, or unapproved checks.
- Any uncertain connector orientation, J9/JP3 identity, J1 polarity, power
  state, or probe access is a stop condition—not permission to guess.

## Concise physical inspection checklist — no changes

Only after separate approval for an unpowered visual inspection, record the
as-found state; do not move, unplug, tighten, or electrically test anything.

- [ ] Confirm all sources are disconnected and stored-energy handling is
      covered by the approved procedure.
- [ ] **J9:** identify from its silkscreen/designator and record whether open
      or closed. Do not change it.
- [ ] **JP3:** identify the IHM08M1 jumper and record its as-found state. Do
      not change it.
- [ ] **J3:** record connector key/pin-1 mark and viewing direction; compare
      with schematic contacts 1=H1, 2=H2, 3=H3, 4=+5V, 5=GND.
- [ ] **Hall harness:** record whether seated and its routing without pulling,
      unplugging, or back-probing. Treat it as connected if uncertain.
- [ ] **Nucleo power selection:** record MB1367 JP5 (PWR) position/source
      selection and relevant solder bridges against the exact MB1367 drawing
      and UM2505. Record JP6 (IDD) separately; it is not the source selector.
- [ ] Record J1 cable condition as a physical observation only if directly
      inspected; the existing `USER_REPORTED_RESOLVED` status is not a pass.
- [ ] Identify whether J3-4 and J3-5 are safely accessible with the harness
      as found. If access would require a loose probe between adjacent
      contacts, back-probing, or disturbing the harness, mark BLOCKED.

## USB / ST-LINK to Hall-supply path analysis

### Schematic route candidate and selection

The documented net/contact relationships establish IHM J3-4 as Hall `+5V`
and its association with Nucleo CN7-18 (`Encoder/Hall PS voltage`). The
expected USB-powered route to verify against the exact MB1367 schematic and
UM2505 is:

`CN1 ST-LINK USB VBUS -> U5V (USB-derived 5 V) -> MB1367 JP5 (PWR) source selection -> board 5 V/E5V distribution -> CN7-18 -> IHM J3-4`

This is a **candidate topology**, not a verified end-to-end net trace for the
installed boards. It is conditional on the actual JP5 source selection and
any applicable bridges. The exact selector contacts, intervening protection/
switch components, source limits, reverse-current path, and whether the
selected board's CN7-18 is driven from USB must be checked on the MB1367
Rev D01 schematic and UM2505 before power is applied. ST PDF retrieval was
unavailable during this review; the exact pages could not be rechecked.

Relevant configuration points:

- **MB1367 JP5 (PWR):** Nucleo power-source selection; record its as-found
  position and match it to the exact MB1367/UM2505 documentation. Do not
  assume or change its position.
- **MB1367 JP6 (IDD):** current-measurement link, not the USB-vs-external
  source selector.
- **MB1367 JP1 / solder bridges:** record any relevant power-routing options
  only after identifying them in the exact schematic. Do not infer their
  function from the reference designator or change them.
- **IHM08M1 J9:** UM1996 warns that closing J9 with more than 12 V applied at
  J1 risks Nucleo damage. This does not prove the USB-to-J3 path. State is
  unknown; do not change it.
- **IHM08M1 JP3:** Hall pull-up selection, not the J3 +5V source selector.
  State is unknown; do not change it.

### Unresolved and safety implications

- The candidate route is not yet confirmed from source to destination on the
  exact board revision. Do not treat the net association above as proof that
  USB either does or does not power J3.
- Since J3-4 is the documented +5V contact, any verified path that powers
  CN7-18 from USB could also apply supply to an attached Hall sensor. The
  harness may still be connected. Sensor supply limits are unknown, so a
  USB-only setup is not automatically safe for the motor sensor.
- If an external source is applied to J1, the IHM08M1/Nucleo interconnect and
  J9 configuration may provide an additional power path. Multiple sources,
  an incorrectly selected power jumper, or a powered Hall signal with MCU
  3V3 absent/ramping can create back-feed or partial-power conditions. The
  reviewed Hall clamps do not establish safe injection behavior. This is
  analysis of unresolved paths, not a claim that back-feed was measured.
- PB10 is TT_a, not 5V tolerant. No Hall-output voltage or MCU-pad voltage
  has been measured. Do not infer protection from the series resistor and
  Schottky-clamp schematic.
- Because the exact source path, fitted options, jumper state, and sensor
  limits are unresolved, **do not connect USB for this measurement request**
  until the blockers below are closed and a separate test is approved.

## Proposed first AM33C measurement — request only

**Proposed measurement:** static DC voltage from verified J3-4 Hall `+5V` to
J3-5 Hall `GND`, with the Hall harness left in its as-found state, J1
unpowered, Jesverty disconnected, and the Nucleo powered only by an
independently verified approved USB/ST-LINK configuration. This would test
the supply rail only; it would not validate H1/H2/H3 or MCU-pad safety.

### Blocking preconditions

Do not perform this test unless all conditions are documented and separately
approved:

1. Exact MB1367 power-path documentation establishes how the selected USB
   source reaches or is isolated from CN7-18/J3-4, permitted source limits,
   and reverse-current behavior for the observed jumper/bridge configuration.
2. Exact IHM schematic applicability or a matching board-revision drawing,
   plus installed board markings/population and J9/JP3 state, are reviewed.
3. Nanotec supplies the DB42S03 Hall-sensor operating supply range and the
   proposed rail is inside it.
4. An approved unpowered inspection positively identifies J3 pin numbering,
   the as-found harness state, and safe, separated meter contact points.
   If the harness occupies J3 and no safe contact is available without
   back-probing or unplugging it, **the test is blocked**. Do not improvise
   with loose probes or use CN7 as an assumed substitute.
5. Meter manual/input limits and probe insulation are checked; a reviewer
   approves the exact procedure and operator. No other external supply is
   connected.

### DMM setup and sequence (only after approval)

1. With all power absent, put the black lead in `COM` and red lead in the
   `V/Ohm` jack. Select DC voltage (`V⎓`), initially on a range above 5 V or
   autorange. Never use current, resistance, or continuity mode on a powered
   circuit. Do not use a current jack for this test.
2. With the board unpowered, attach insulated clips to the separately
   verified J3-5 ground and J3-4 +5V contacts. Do not hand-hold probes on
   adjacent pins. Do not contact MCU package pads. If leads cannot be
   attached securely without risk of bridging or disturbing the harness,
   stop; do not measure.
3. Have the reviewer verify lead placement and polarity before power is
   applied. Keep J1 unpowered, Jesverty disconnected, no batteries, no motor
   power, and no changes to jumpers or wiring.
4. Apply only the specifically approved USB/ST-LINK power source. Record the
   reading, meter/range, lead points, board/jumper observations, USB source,
   and a time-stamped photograph of the display and safe setup.
5. Remove USB power before detaching leads. Do not continue to Hall signal
   tests, rotation, flashing, PWM, or gate-driver tests.

### Acceptance and immediate stop criteria

- Expected result is **nominal +5V**, because that is the schematic net
  designation. A numeric pass interval is **not currently available**: the
  M7 evidence lacks both the exact MB1367 output tolerance for the installed
  USB path and the DB42S03 Hall-supply operating range. Do not invent a
  tolerance such as 4.75–5.25 V.
- Before testing, a reviewer must document the board-allowed interval
  `[Vboard_min, Vboard_max]` and sensor-allowed interval
  `[Vsensor_min, Vsensor_max]`. Pass the supply reading only if it is stable
  and lies in their intersection
  `[max(Vboard_min, Vsensor_min), min(Vboard_max, Vsensor_max)]`, and only
  if all path and access preconditions above are satisfied. If either range
  is missing, the test remains blocked and its result is `UNKNOWN`.
- Stop and remove USB power for an absent, negative, unstable, or
  out-of-interval reading; unexpected board activity; unexpected heating,
  odor, sound, or motor movement; lead movement; ambiguous contact identity;
  or any evidence of unintended power on J1 or another rail. Do not touch
  or reconfigure the stack while powered.
- A passing +5V reading does not clear the PB10 input-voltage, Hall-output,
  power-sequencing, gate-inhibit, or G1 safety blockers.

## M7 evidence register

| Item | Source / evidence needed | Expected | Observed | Result | Date |
|---|---|---|---|---|---|
| Board identity | Physical markings/photo; user confirmation is separate evidence | MB1367-G474RE-D01; MB1191-C01 Rev C | User-confirmed; no new physical observation | UNKNOWN for M7 inspection | — |
| IHM schematic applicability | ST matching revision drawing or written confirmation | Version 3 applicability to MB1191-C01 Rev C established | Not established | UNKNOWN | — |
| J9 / JP3 state | Approved unpowered visual inspection | Positively identified and recorded, unchanged | Not observed | UNKNOWN | — |
| J1 cabling | User report, then approved direct observation/electrical verification | Issue resolved and cable safely terminated with correct polarity | User reports resolved; external photos unavailable here; no physical/electrical verification | USER_REPORTED_RESOLVED / verification pending | 2026-11-27 |
| J3 orientation / harness | Approved visual observation only | Pin 1 and as-found harness state unambiguous | Previously reported connected; current state unknown | UNKNOWN | — |
| Safe voltage access | Close photo and probe-clearance review | Separate contacts accessible without back-probing/short risk | No access point approved | UNKNOWN / TEST BLOCKED | — |
| USB-to-CN7-18 path | MB1367 Rev D01 schematic, UM2505, and observed JP5/bridge state | U5V-to-CN7-18 path, limits and reverse-current behavior established | Candidate route identified; exact component path not rechecked | UNKNOWN / TEST BLOCKED | — |
| DB42S03 Hall supply range | Nanotec motor-specific specification | Numeric min/max and supply current known | Not established | UNKNOWN / TEST BLOCKED | — |
| J3-4 to J3-5 voltage | Approved AM33C test record | Inside documented board/sensor range intersection | Not measured | UNKNOWN / NOT AUTHORIZED | — |
| G1 independent inhibit | Hardware evidence and reviewed test record | Independent gate-disable path established | Not established | HOLD | — |

**M7 result:** preparation only. No physical inspection, measurement, power-up,
wiring/jumper change, firmware flash, or motor operation was performed.
