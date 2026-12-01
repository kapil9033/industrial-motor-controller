# Nanotec DB42S03 drawing review

Source: operator-uploaded DB42S03.pdf, single-page Nanotec drawing DB42S03, revision 4, 24 October 2014. Visually inspected specification table (lower left) and wiring diagram (lower right). Manufacturer data are not commissioning settings.

| Field | Drawing value |
|---|---|
| Connection | Delta |
| Poles / phases | 8 / 3 |
| Pole pairs (derived) | 4 |
| Hall impulses/rev | 24 |
| Rated voltage | 24 VDC |
| No-load / rated / peak current | 0.2 / 1.79 / 5.4 A |
| Phase-to-phase resistance | 1.5 ohm ±15% at 25 C |
| Phase-to-phase inductance | 2.1 mH ±20% at 1 kHz |
| Rated / no-load speed | 4000 / 6200 rpm |
| Rated power | 26 W |
| Rated / peak torque | 0.0625 / 0.19 Nm |
| Torque constant | 0.035 Nm/A |

Drawing wire labels: motor yellow U, red V, black W; Hall red +5 V, blue H1, white H2, green H3, black GND. Manufacturer six-column phase/Hall chart present; HI/LOW/X denote motor phase roles. The host profile maps these roles to the STM32 bit order H1=bit0, H2=bit1, H3=bit2 and logical sequence 6,2,3,1,5,4. This is a candidate table only; `physical_mapping_qualified=false`, no target executes it, and no Hall output topology or safe operating limit is inferred. Arrow does not explicitly identify shaft-end CW/CCW convention. No installed harness proof or phase-alignment measurement is claimed.

Portable profile constants updated, pole pairs populated in inventory. Existing host compatibility result becomes NominalMatchOnly rather than Incomplete; this is strictly structural/nameplate screening, never hardware authorization. No executable commutation table, ADC/PWM or target activation introduced. Tests updated but not run here. All G1 entries remain open. No repeat photos, flash, wiring or power changes requested.
