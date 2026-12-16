# Safety and bring-up checklist

**Current status (2026-12-16):** B1–B3 experimental bench functionality reported complete. G1 qualification remains open. Default for inspections, development and debugging: motor power disconnected. This checklist does not authorize additional powered tests. See [current context](../../PROJECT_CONTEXT.md).

This document records engineering evidence. It is not a certification or authorization to energize the inverter, even when every checklist item is ticked.

## G0 — Assembly inspection, ALL POWER DISCONNECTED

- [ ] Jesverty unplugged or output disabled; check output voltage is zero before handling terminals.
- [ ] No batteries connected; DRV8312EVM and second motor isolated from this setup.
- [ ] Verify the user-reported J1 cabling resolution by direct unpowered inspection; confirm polarity, insulation, secure termination, and strain relief. Do not infer verification from unavailable external photos or alter wiring without separate approval.
- [ ] Confirm J1 polarity (+VIN, GND) from the actual PCB legend and independent measurement.
- [ ] Inspect J9 **OPEN**, including correct identification of J9 rather than a neighboring jumper.
- [ ] Verify IHM08M1 JP1/JP2/JP3/J5/J6 and STM32 board power jumpers against the chosen ST software mode.
- [ ] Verify all 3 motor phase wires at J16; ensure no strands or shorts.
- [ ] Verify Hall cable ground/supply and H1/H2/H3 mapping; do not assume pin order by plug fit.
- [ ] Check physical shield stacking and clearance; boards supported on a nonconductive surface.
- [ ] Mechanically secure motor and guard shaft; keep loose leads clear.
- [ ] Provide a reliable DC power removal mechanism and appropriately rated input protection.
- [ ] Confirm no unsafe connection from bench supply earth to DC output without grounding design.

### M7 unpowered physical-inspection record

Use [m7_physical_inspection_worksheet.md](m7_physical_inspection_worksheet.md)
for the J9/JP3, J1, J3/harness, Nucleo power-selection, meter-access, and
motor-mount observations. Its initial state is UNKNOWN; do not mark items
passed from schematics or prior photographs. It authorizes no handling,
measurement, jumper/wiring changes, or power-up. Keep G1 HOLD.

## G1 — Logic-only / inverter disabled

- [ ] Review STM32G474 target pin mapping and default reset pin states.
- [ ] Use firmware that explicitly forces inverter off; **blink test is not proof of safe PWM states**.
- [ ] Verify no inadvertent gate enable on reset, debugger halt or firmware failure.
- [ ] Validate Hall supply voltage on board before connecting Hall supply to motor harness.
- [ ] Measure all Hall inputs against MCU input limits; manually rotate shaft to record six valid Hall codes.
- [ ] Check driver fault signal and software fault reporting.
- [ ] Log USB-versus-external supply jumper arrangement.

## G2 — Protection verification, no intentional torque

- [ ] Verify PWM polarity, complementary outputs, dead time, timer BREAK and actual gate shutdown with suitable instruments.
- [ ] Validate ADC/shunt scaling and current-offset calibration.
- [ ] Validate hardware overcurrent response at a safe method/level without destructive short testing.
- [ ] Validate undervoltage/overvoltage handling and regeneration protection.
- [ ] Document current limits suitable for DB42S03 (rated 1.79 A is not same as supply current, 5.4 A is peak).
- [ ] Qualified review of power-stage wiring, shielding and thermal constraints.

## G3 — First controlled movement

- [ ] G0–G2 evidence accepted.
- [ ] Properly clamped motor, guarded shaft, unobstructed emergency power removal.
- [ ] Supply voltage/current settings and firmware acceleration/current/speed limits validated for the exact motor.
- [ ] Physical overcurrent/overvoltage protection and fault response verified; do not rely solely on Jesverty CC/OCP or 30 A board trip.
- [ ] Motor commutation table/Hall polarity and direction verified against actual wiring.
- [ ] Run only a supervised low-energy startup with a defined abort path.
- [ ] Capture temperature, bus voltage/current, Hall states, status and unexpected behavior.

## Emergency / abort rules

If wiring heats, a capacitor bulges/leaks, the motor behaves unexpectedly, or supply reports abnormal current: stop the test using the available **physical DC power disconnect** without reaching into live circuitry. Do not unplug the motor phases or Hall sensors while powered. Wait for DC-link capacitors to discharge and verify voltage with the meter before touching terminals.

A software Stop button is **not** a safety-rated emergency stop.

## Verification log template

| Date/time | Gate | Inspector | Instrument + calibration info | Measurements / evidence | Pass / Hold |
|---|---|---|---|---|---|
| YYYY-MM-DD | G0 | TBD | TBD | Photos and continuity/voltage readings TBD | HOLD |
