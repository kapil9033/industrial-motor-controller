# DOC-003 — Overall system architecture (initial)

## Context
Industrial PLC / PC → EtherCAT (future) → application & CiA 402 → motor loops → PWM/ADC/encoder hardware → inverter → BLDC motor. Feedback from current sensors and encoder closes the loops. Power-stage hardware must independently disable switching when a critical fault is detected.

## Architectural components
| ID | Subsystem | Owner in solo prototype | Interface |
|---|---|---|---|
| SYS-01 | Power electronics | Integrate eval board; external review for custom PCB | PWM, gate enable, shunts, DC bus |
| SYS-02 | Embedded hardware | You | HAL `IPwm`, `ICurrentSense`, `IRotorSensor` |
| SYS-03 | Motor control | You | `CurrentLoop`, transforms, PI control |
| SYS-04 | Communication | You after motor bring-up | Drive commands, telemetry, faults |
| SYS-05 | Protection | You + independent hardware review | Trip signal, fault state, enable gate |
| SYS-06 | Firmware platform | You | Boot, scheduling, parameters |
| SYS-07 | PC software | You | Versioned local diagnostic protocol |
| SYS-08 | Verification | You, external lab later | Unit, HIL, EMC and protocol testing |

## Runtime boundaries
- **20 kHz proposed**: hardware-timed PWM/current sensing and fast current regulation (no blocking I/O or dynamic allocation).
- **1 kHz proposed**: speed/position control and cyclic command processing.
- **10–100 Hz proposed**: thermal, telemetry, noncritical diagnostics.
- **Asynchronous**: fault ISR and hardware trips must preempt ordinary software tasks.
- These frequencies are provisional; derive WCET and stability after hardware/motor selection.

## Architecture principles
1. Hardware faults can force a safe electrical state without a functional main application.
2. Startup remains DISABLED until explicit initialization and authorization.
3. Pure control math is unit-testable on a host.
4. Vendor HAL and EtherCAT dependencies live behind adapters.
5. MCU target builds and host simulations are different artifacts.
6. No claim of STO or functional safety certification for this scaffold.

## M13 six-step control boundary

The portable `motor_control/SixStepCommutator` holds a caller-provided
six-entry forward/reverse table keyed by a validated Hall sequence. The
application `SixStepDrive` owns Hall validation, start/stop/disable handling,
the M11 drive-state guard and fault latching. Its output is a requested L6398
input pattern and duty value. It has no direct MCU register access.

The STM32 M13 target compiles this code while retaining TIM1 and all gate pins
disabled. It makes no motor-specific commutation choice. The DB42S03 Hall
sequence establishes only logical Hall direction. Phase-to-Hall alignment is
unassigned and the target commutation table remains absent. See
`docs/commutation_tables.md` and the target review for the evidence required
before creating a table.

Hardware output control is a separate adapter boundary. A future adapter must
not apply a drive request unless the independent gate-disable path, powered
driver input states, TIMER BREAK route, output polarities and dead time have
passed their reviewed validation. Disabling in software is a commanded state,
not an independent hardware shutdown claim.

## TODO
- [ ] Add SysML/C4 system context, ports and explicit electrical pin mapping.
- [ ] Specify interface timing budgets and queue/drop policy.
- [ ] Define power supply topology, grounding, isolation and regeneration path.
- [ ] Add stepper architecture as a separately reviewed power-stage option.
