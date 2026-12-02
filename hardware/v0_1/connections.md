# Wiring and jumper inspection (unpowered only)

**Do not use this page as an authorization to apply motor power.** Connector orientation/pin numbering must be taken from the precise board revision, ST's schematic, and independent measurement.

![Connection overview](diagrams/bench_connections.svg)

## Power: Jesverty → inverter J1

| Supply terminal | Intended destination | Acceptance evidence |
|---|---|---|
| + (red) | J1 marked +VIN | Photo and zero-power continuity/polarity review |
| − (black) | J1 marked GND | Photo and zero-power continuity/polarity review |
| Protective-earth terminal (if present) | NOT automatically connected to J1 GND | Follow supply and system grounding guidance; don't assume earth and DC return are interchangeable |

**J1 cable status:** the user reports that the cabling issue has been resolved. Photographs were reviewed externally but are unavailable in this workspace; no photo verification is claimed here. Physical condition, termination, and polarity remain pending direct verification. Do not adjust, disconnect, replace, or energize the wiring as part of M7. Any future power test requires separate approval, verified polarity, suitable insulated termination, and strain relief.

Do not use 24 V as an initial default merely because the motor nameplate is 24 V. Voltage, current, thermal and regenerative-energy limits require a reviewed test plan.

## Motor: inverter J16 → DB42S03

| Board output | Reported motor wire |
|---|---|
| OUT1 | Yellow |
| OUT2 | Red |
| OUT3 | Black |

These are the **reported** phase-wire positions and require continuity checks against the actual cable and datasheet. Phase order determines rotation and commutation sequence; never assume it is verified from a photograph.

## Hall connector: inverter J3 → motor

Hall-interface functional signals: H1, H2, H3, Hall supply, sensor ground. A five-contact connector can still be inserted or wired incorrectly. The Hall harness was previously reported connected to J3; its present state is unknown, so treat it as possibly connected. Do not unplug it or assume it is disconnected.

The official Nanotec DB42S03 drawing lists red +5V, blue H1, white H2, green H3, and black GND. This confirms the motor drawing's wire-function labels, not the physical harness, plug orientation, or logic output levels. Do not connect or rearrange the Hall cable based on colors alone. See [M6 Hall interface validation and integration build](hall_sensor_validation.md) for electrical compatibility blockers and the approval-gated test plan. Never connect 24 V to sensor pins.

Do not connect the DB42-K2V41445 encoder or D-Sub adapter yet.

## Jumpers — ST UM1996 Rev 4, section 2.2 and Table 1

| Part | Six-step planning configuration | Important qualification |
|---|---|---|
| **J9** | **OPEN** | When closed, ST warns that >12 V at J1 risks STM32 Nucleo damage |
| JP1 (IHM08M1) | OPEN | Six-step current-sense configuration |
| JP2 (IHM08M1) | OPEN | Six-step current-sense configuration |
| JP3 (IHM08M1) | CLOSED | Hall/encoder pull-up selection |
| J5 (IHM08M1) | 1-Sh | Single-shunt selection |
| J6 (IHM08M1) | 1-Sh | Single-shunt selection |

ST also specifies Nucleo JP1 open, JP5 (PWR) at E5V, and JP6 (IDD) closed for the manual's operating arrangement. **Do not alter Nucleo power jumpers without matching the exact Nucleo model and chosen USB/external power scheme.** The photograph alone is insufficient to certify the settings.

For eventual **FOC** the ST manual provides different jumper and capacitor configurations; do not reuse this six-step table unchanged.

## Open verification table

| Test | Expected evidence | Measured / observed | Status |
|---|---|---|---|
| J1 cabling | User-reported issue resolved; physical termination/insulation/strain relief and polarity still need direct verification | User-reported resolved; no photos available in this workspace and no direct verification recorded | Pending |
| J9 open | Visual and resistance check with all supply removed | User reports hardware verified; exact reading not recorded | Open |
| JP1/JP2/JP3/J5/J6 | Matches software current-sense mode | Not recorded | Open |
| Motor-phase wiring | Each phase maps to intended terminal | Photo only | Open |
| Hall J3 pin orientation | Identified and electrically checked | Photo only | Open |
| Nucleo power selection | Matches verified board/supply topology | Blink prior to stack only | Open |

Reference: [ST UM1996](references.md).
