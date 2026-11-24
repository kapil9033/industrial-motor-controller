# Prototype hardware baseline — STM32G474 + IHM08M1 + Nanotec DB42S02

Status: planning baseline; **not approved for motor energization**. This is for the first-motion prototype, not the final N6-class product.

## Verified motor (Nanotec DB42S02)
Source: https://www.nanotec.com/fileadmin/files/Datenblaetter/BLDC/DB42/DB42S02.pdf

- Three-phase delta-wound BLDC, 8 poles / 4 pole pairs
- Rated 17 VDC, 42 W, 3.57 A, 8000 rpm, 0.05 Nm
- Peak 10.8 A, 0.15 Nm (not continuous)
- No-load 12000 rpm
- Line-line resistance 0.19 ohm ±10%; line-line inductance 0.245 mH ±20% at 1 kHz
- Torque constant 0.014 Nm/A; note this is vendor-defined; validate units/definitions before control tuning
- Three Hall sensor channels; expected 6 sector transitions per electrical revolution, 24 per mechanical revolution
- Motor phase wires: yellow U, red V, black W. Hall cable: red +5V, blue H1, white H2, green H3, black GND.
- Motor and Hall cables both have red and black wires: identify physically before connecting.

## Inverter (ST X-NUCLEO-IHM08M1)
Source: https://www.st.com/resource/en/user_manual/dm00251088-getting-started-with-x-nucleo-ihm08m1-low-voltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf

- 8–48 V DC nominal; up to 15 Arms board rating; hardware OCP about 30 A peak
- L6398 gate drivers + STL220N6F7 MOSFETs
- Current sense configurable 1-shunt / 3-shunt
- DC input J1, motor phases J16
- **J9 must be OPEN** when motor supply may exceed 12 V (ST warns damage to Nucleo with J9 closed)
- Board-specific jumper/solder configurations depend on 6-step versus FOC: follow UM1996 for the exact board revision and verify by inspection
- Hardware OCP at ~30 A peak cannot be relied upon to protect the 3.57 A rated motor.
- Do not blindly copy pin assignments from different Nucleo boards; verify NUCLEO-G474RE + IHM08M1 schematics and ST Motor Control Workbench mappings.

## Recommended staged path

1. **Offline**: run the included Python GUI simulator; no hardware connection.
2. **Board-only**: create STM32CubeMX project for NUCLEO-G474RE; confirm clock, debug, LED, UART and timer pin assignment; motor power disconnected.
3. **Bench wiring review**: verify board revision, 5V Hall supply, 3.3V MCU input compatibility, jumper configuration, ground and cable polarity.
4. **Inverter-disabled validation**: confirm PWM polarity, deadtime, TIM1 BREAK shutdown, hardware fault path, ADC scaling and shunt offsets on instruments.
5. **Protected bench**: mechanically fix motor, use an appropriately limited supply starting below motor rated voltage, add inline fuse and hardwired power cutoff, account for regeneration; obtain power-stage review.
6. **First motion**: prefer a supported ST MCSDK Hall sensored project for initial spin; command conservative velocity and acceleration only after all preflight checks pass. If supported combination needs a custom Workbench description, validate that before generating code.
7. **Own motor firmware**: replace ST motor-control implementation gradually after reference behavior and safety are measured.
8. **PC link**: add USB/UART read-only telemetry first; later add deliberate enable, speed ramp, reversal interlocks, heartbeat timeout and fault latch.

## Safe firmware requirements to implement before energizing

- Reset → inverter disabled; fault or debug halt → hardware disables drive.
- Independent current limiting/protection sized for this motor, not only the inverter-board 30 A peak trip.
- Valid Hall sequence, direction and speed checks; timer watchdog for missing edges.
- PWM deadtime, polarity, six-step commutation table matched to observed Hall state/phase order.
- Bus voltage, current and temperature monitoring and defined fault responses.
- No unexpected automatic re-enable after reset, lost communication or fault.
- Require validated stop → zero speed → reverse sequence.
- User-side Stop is a software command, **not** a safety-rated emergency stop.

## Unknowns to resolve

- Actual MCU board and revision; expansion board hardware revision
- Available supply and its current-limit/regenerative capability
- Mechanical motor load, shaft guard and fixtures
- Hall connector levels and correct pins on the exact stacked boards
- Current-sense transfer function and OCP reference setting
- ST MCSDK / Workbench version and generated board-specific pin mapping
- Safe maximum startup currents, speed and acceleration established by test

## Proposed UI protocol (not implemented on MCU yet)

Commands should eventually be versioned and acknowledged, e.g.:
`HELLO`, `STATUS`, `SET_SPEED 100`, `STOP`, `CLEAR_FAULT` with bounded input validation.
Do **not** treat the offline simulator as a real transport or permit a GUI to directly manipulate PWM registers.
