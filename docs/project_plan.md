# DOC-009 — Work packages and milestone gates

Current execution queue: B1–B3 functional bench milestones operator-reported complete; B4 current feedback/protection next, then B5 closed loops, B6 continuous qualification, B7 multi-motor integration. See [current context](../PROJECT_CONTEXT.md). Legacy work packages below remain requirements, not a reset of progress.

| Work package | Owner | Gate / evidence |
|---|---|---|
| WP-00 Requirements | You | Reviewed baseline and acceptance tests |
| WP-01 Infrastructure | You | Host CI green; offline reproducible build |
| WP-02 Motor model | You | Parameterized simulation vs measurements |
| WP-03 STM32 BSP | You | PWM/ADC/encoder scope logs, no motor power |
| WP-04 Inverter integration | You + hardware reviewer | Safety checklist and qualified first-power plan |
| WP-05 Control | You | Verified and tuned current → speed → position loops |
| WP-06 Fault handling | You + reviewer | Tested fault matrix and restart policy |
| WP-07 EtherCAT | You | CiA 402 state and timing tests, test master |
| WP-08 Commissioning | You | CLI → GUI, protocol tests |
| WP-09 Qualification | You + lab | EMC/conformance/environmental reports |

## Recommended order
M0: host build + requirements → M1: safe MCU peripheral bring-up → M2: sensored low-power rotation → M3: validated FOC → M4: speed/position → M5: EtherCAT / CiA 402 → M6: custom power PCB → M7: pre-compliance.

## TODO
- [ ] Assign risk, effort, estimates and milestone acceptance evidence.
- [ ] Replan after actual availability of board, motor and lab equipment is known.
