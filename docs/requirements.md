# DOC-002 — System requirements (draft)

Status: **DRAFT / NOT BASELINED**. Each entry needs a testable condition and revision control. The initial V0.1 target is **24 V nominal, low-current sensored BLDC only**, not a production 6 A N6 equivalent.

| ID | Requirement | Verification | Status |
|---|---|---|---|
| SYS-REQ-001 | At boot, motor power outputs shall remain disabled until explicit enable and successful safety prerequisites. | Test and hardware inspection | Draft |
| SYS-REQ-002 | On an identified critical electrical fault, hardware shall independently block unsafe switching. | Hardware fault injection | Draft |
| SYS-REQ-003 | Firmware shall provide measured/estimated motor speed and an operator-set speed target. | Integration test | Draft |
| SYS-REQ-004 | Software shall support bounded PI current/velocity regulation without invalid numerical output. | Unit and system tests | Draft |
| SYS-REQ-005 | Faults shall be latched until a defined reset procedure is executed. | Unit/integration tests | Draft |
| SYS-REQ-006 | Prototype communication shall support offline host simulation without hardware. | Host build/test | Draft |
| SYS-REQ-007 | Target hardware shall execute current-loop control on a deterministic timer schedule. | Timing measurement | Draft |
| SYS-REQ-008 | Any communication watchdog expiry during operation shall trigger a configured motion-dependent fault reaction. | HIL test | Draft |
| SYS-REQ-009 | Future EtherCAT mode shall implement applicable CoE/CiA 402 requirements. | Conformance + interoperability | Future |
| SYS-REQ-010 | No uncontrolled restart shall occur following critical fault or power cycling. | System fault test | Draft |

## Open product questions
- Motor: pole pairs, R/L, back-EMF constant, rated current, encoder and load inertia?
- Operating envelope: voltage limits, 6 A RMS phase versus supply current, motor thermal constraints?
- Mechanical load: vertical axis, brake, backdrive and stop behavior?
- Accuracy: speed tracking, overshoot, settling, current ripple and measurement tolerance?
- Industrial interface: EtherCAT cyclic modes, cycle time and supported objects?
- Compliance: installation environment, safety claim, EMC and security obligations?

## TODO
- [ ] Interview target OEM/define application scenario, use cases and edge conditions.
- [ ] Replace vague limits with measured numeric thresholds and environmental conditions.
- [ ] Allocate each requirement to subsystem(s), tests, and evidence owners.
- [ ] Include security, availability, manufacturing and maintainability requirements.
