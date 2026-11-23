# SYS-01 / SYS-02 — Hardware

First prototype: evaluation boards with **no custom PCB**. For commercial hardware, split electrical design into DC input/protection, logic supply, 3-phase inverter, current sensing, feedback, EtherCAT networking, connectors and thermal/mechanical enclosure.

## TODO
- [ ] Record exact board revisions, MCU pinout and gate driver logic polarities.
- [ ] Calculate switch SOA, shunt dissipation, DC link ripple, thermal limits.
- [ ] Choose voltage/current sensor ranges and ADC transfer functions.
- [ ] Validate grounding, galvanic isolation needs, creepage, shielding and EMC.
- [ ] Specify independent inhibit path and emergency power disconnect.
- [ ] Design appropriate regenerative energy management and braking strategy.
- [ ] Create schematic/PCB/BOM only after independent hardware design review.
