# Prototype V0.1 — bench hardware and safety

**Status (2026-12-16): B1–B3 experimental bench functionality operator-reported complete; G1 hardware qualification open.** See [current project context](../../PROJECT_CONTEXT.md). This is not a new authorization for powered testing.

This page is the entry point for SYS-01/SYS-02 prototype hardware documentation. It records what was **reported**, what was **visible in submitted photographs** (2026-11-26), and what still needs **measurement**. User confirmation of a wiring inspection is not a substitute for measured results or safety validation.

![Functional wiring diagram](diagrams/bench_connections.svg)

## Documentation map

- [Equipment inventory](inventory.md)
- [Wiring and jumper verification](connections.md)
- [Bench safety and pre-power checklist](safety_checklist.md)
- [Firmware pin mapping and verification status](firmware_pin_mapping.md)
- [Gate-driver control and protection review checklist](gate_driver_safety_checklist.md)
- [M6 Hall interface validation and integration build](hall_sensor_validation.md)
- [Photo record and capture instructions](photos/README.md)
- [Manufacturer references](references.md)

The official NUCLEO-G474RE MB1367-G474RE-D01 schematic, X-NUCLEO-IHM08M1
version 3 schematic, and UM1996 Rev 4 were reviewed for the M3 pin trace.
The installed IHM08M1 is user-reported as MB1191-C01 Rev C, but the available
IHM schematic does not identify that revision. See
[firmware pin mapping and verification status](firmware_pin_mapping.md) for
the signal routes, unresolved board-level checks, and safety blockers.

## Prototype definition

- Control board: ST NUCLEO-G474RE, MB1367-G474RE-D01.
- Power stage: ST X-NUCLEO-IHM08M1, mounted onto Nucleo; user identifies it as MB1191-C01 / Rev C, the current production revision.
- First motor: Nanotec DB42S03 (24 V nominal, 26 W, 4000 rpm rated).
- Alternative motor: Nanotec DB42-K2V41445 with rear encoder, **not connected for initial experiments**.
- Supply: Jesverty adjustable 30 V / 10 A / 300 W.
- Meter: AstroAI AM33C digital multimeter.

## Current evidence

The user reports that the blink firmware has run successfully and later confirms inspecting the hardware connections. Four uploaded photographs show the mounted inverter, power-lead clips, motor wires, terminal connector and power supply (see [photo record](photos/README.md)). These pictures **cannot verify** continuity, exact connector pin assignments, jumper identities or safe current limits.

The pictures show **exposed alligator clips used at the motor DC input**. This is a recorded as-found condition, **not a recommended connection**. Before power-up, replace with suitably rated insulated wires terminated securely in J1. Do not use a photo of the original configuration as an installation instruction.

## Never infer hardware safety from a blinking LED

The previously flashed blink program does **not** constitute verified PWM/gate-driver control or fail-safe initialization. Motor outputs must remain electrically disabled until MCU/peripheral pin configuration, protection logic, supply path, sensor levels, and inverter hardware shutdown are verified.

## Release gates

- **G0:** Unpowered assembly and wiring inspection — evidence recorded in checklist.
- **G1:** MCU/logic-only diagnostics, inverter disabled — Hall levels and fault input confirmed.
- **G2:** Instrumented PWM and hardware shutdown validation, no motor torque.
- **G3:** Controlled first-movement test with motor securely mounted, protected power supply and validated current limits.

No gate is automatically passed by checking boxes in Markdown. Log operator, date, instruments and measured values. 
