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

## TODO
- [ ] Add SysML/C4 system context, ports and explicit electrical pin mapping.
- [ ] Specify interface timing budgets and queue/drop policy.
- [ ] Define power supply topology, grounding, isolation and regeneration path.
- [ ] Add stepper architecture as a separately reviewed power-stage option.
