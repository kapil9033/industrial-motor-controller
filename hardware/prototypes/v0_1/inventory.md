# Hardware inventory — prototype bench

| Item | Quantity | Role | Status / notes |
|---|---:|---|---|
| STM32 NUCLEO-G474RE (MB1367-G474RE-D01) | 1 | MCU, debugger, USB/ST-LINK | Board revision confirmed from physical marking 2026-11-27; user reports fitted STM32G474RET6 in LQFP64 and confirms it against a reliable board record on 2026-12-01; supporting record not attached here |
| ST X-NUCLEO-IHM08M1 (MB1191-C01, Rev C) | 1 | 3-phase inverter, gate drivers, shunts and Hall interface | Stacked; user visually confirmed the physical MB1191-C01 / Rev C board label and confirms ST version 3 schematic applicability on 2026-12-01; supporting revision-matched record not attached here. Current-production status remains user-reported. User also supplied SN/lot/PO/E308301 label. Installed assembly options remain unverified. |
| AstroAI AM33C 2000-count DMM | 1 | Resistance, continuity, voltage | Low-ohm readings need probe-lead correction |
| Jesverty DC supply 30V/10A/300W | 1 | Controlled DC supply | Current-limit mode is not a substitute for fast hardware overcurrent protection; verify OCP / OPN behavior from supply manual |
| Nanotec DB42S03 BLDC | 1 | Initial motor-under-test | 24 V nominal, 26 W, 4000 rpm, 1.79 A nominal per manufacturer DB42 overview; Hall harness was previously reported connected to IHM08M1 J3, current physical state not rechecked—treat as possibly connected |
| Nanotec DB42-K2V41445 with rear encoder | 1 | Later encoder-based motor experiments | Exact motor/encoder voltages and pinout **not yet verified** |
| Encoder D-Sub breakout to five terminal positions | 1 | Later sensor wiring | Mechanical mating does not establish electrical compatibility |
| TI DRV8312EVM | 1 (previous equipment) | Alternative driver experiments | Do not connect in parallel to IHM08M1 |
| Existing Segway motor | 1 (previous equipment) | Future higher-power experiments | Not part of G0–G3 |
| Previously discussed batteries | As owned | Alternative energy source | Keep disconnected throughout early testing |
| Existing computer / Mac | 1 | STM32 programming, logs, commissioning UI | ST-LINK blink demonstrated |

## Motor data from manufacturer

**Nanotec DB42S03**: 24 V nominal; 26 W; 4000 rpm rated; 1.79 A rated; 5.4 A peak (not continuous). Verify all electrical details and cable labels against the exact delivered motor.

**X-NUCLEO-IHM08M1** (ST UM1996 Rev 4): inverter input 8–48 V DC, output up to 15 A RMS and ~30 A peak board protection threshold; neither rating is a safe operating limit for the DB42S03.

## TODO

- [ ] Add dated nameplate photos confirming the reported PCB revision (redact serial numbers if publishing).
- [ ] Record supply manual/model number, measured output voltage, current-limit settings and response behavior.
- [ ] Record motor Hall signal voltage levels and pull-up requirements.
- [ ] Record pinout for DB42-K2V41445 and actual D-Sub adapter, not inferred from color.
- [ ] Add fuse type/rating, motor guard/mount details and emergency power removal mechanism.
