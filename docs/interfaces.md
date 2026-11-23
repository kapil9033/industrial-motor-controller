# DOC-006 — Interface control document (draft)

| Interface | Producer → Consumer | Signals/data | Timing | State |
|---|---|---|---|---|
| PWM | MCU timer → inverter | 3-phase complementary PWM, gate enable | nominal 20 kHz | NOT WIRED |
| Sense | shunts / ADC → current loop | amperes, timestamp, validity | PWM synchronized | NOT WIRED |
| Rotor | encoder/Hall → controller | electrical angle, speed, validity | asynchronous/sampled | NOT WIRED |
| Trip | comparator / gate driver → PWM break | hard fault | asynchronous | NOT WIRED |
| USB | PC tool ↔ device | version, parameter, telemetry | non-real-time | DESIGN ONLY |
| EtherCAT | ESC ↔ MCU | PDO/SDO/AL state/DC sync | target 1 kHz | FUTURE |

## TODO
- [ ] Create actual MCU pin assignment, voltage levels and connector pinout.
- [ ] Define units, scaling, endianness, bounds, timeouts and error responses for each signal.
- [ ] Specify analog front end, isolation, fault propagation and test points.
- [ ] Define versioned wire protocol, authentication and firmware update policy.
