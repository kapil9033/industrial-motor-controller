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

Drawing wire labels: motor yellow U, red V, black W; Hall red +5 V, blue H1, white H2, green H3, black GND. Manufacturer six-column phase/Hall chart present; HI/LOW/X denote motor phase roles. The host profile maps these roles to the STM32 bit order H1=bit0, H2=bit1, H3=bit2 and logical sequence 6,2,3,1,5,4. The user reports that the physical Hall/phase mapping has been verified; the profile's `physical_mapping_qualified` flag reflects that report. A detailed measurement record and six driver-side gate-waveform evidence are not present here. No Hall output topology or safe operating limit is inferred. The drawing arrow does not explicitly identify shaft-end CW/CCW convention, which remains unassigned.

The user report entered on 2026-12-07 says that the DB42S03 and L6398/IHM08M1 ratings were reviewed against manufacturer datasheets; the underlying review date was not supplied. The user confirms the testbench setup is unchanged and considers the reported verifications current; the record date is not a validity cutoff. This review does not establish installed operating limits or protection settings. Portable profile constants were updated and pole pairs populated in inventory. Existing host compatibility result becomes NominalMatchOnly rather than Incomplete; this is strictly structural/nameplate screening, never hardware authorization. All G1 entries remain open. No repeat photos, flash, wiring or power changes requested.
