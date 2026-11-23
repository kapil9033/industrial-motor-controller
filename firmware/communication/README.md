# SYS-04 — EtherCAT and CiA 402 (not implemented)

Do **not** represent this scaffold as an EtherCAT-certified drive. Real operation requires an EtherCAT SubDevice Controller, a legally usable stack, object dictionary, CoE, CiA 402 state machine, synchronization, ESI XML, timeouts, conformance testing and actual hardware.

## Planned layout
- `ethercat/` hardware-specific ESC and vendor stack adapters.
- `cia402/` application state/profile and object mapping.
- `usb/` local commissioning protocol.

## TODO
- [ ] Evaluate LAN9252 versus MCU with integrated ESC and PCB implications.
- [ ] Review EtherCAT Technology Group membership/vendor-ID requirements.
- [ ] Select and license a stack; implement AL, mailbox, SDO, PDO and DC tests.
- [ ] Implement drive profile and supported modes using official specifications.
- [ ] Build ESI file and validate with an EtherCAT master and test tool.
