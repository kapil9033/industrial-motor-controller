# SYS-06 — Platform services (planned)

Target services: FreeRTOS for slow tasks, independent high-priority current ISR, watchdog, parameter storage, logging, bootloader, secure update and manufacturing provisioning.

## TODO
- [ ] Reserve the FOC ISR outside blocking FreeRTOS activity.
- [ ] Define memory budget, interrupt priorities and WCET measurements.
- [ ] Validate power-loss-safe parameter writes and CRC.
- [ ] Plan bootloader with image verification, recovery and key provisioning.
