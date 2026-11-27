# Manufacturer references and evidence hierarchy

1. **STMicroelectronics UM1996 Rev 4 (March 2024)** — X-NUCLEO-IHM08M1 user manual. Reviewed pages 4–7, 12, and 20 for power/jumper warnings, CN7/CN10 assignments, Hall/sensing functions, and SDK signal-polarity parameters: https://www.st.com/resource/en/user_manual/um1996-getting-started-with-xnucleoihm08m1-lowvoltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
2. **STMicroelectronics X-NUCLEO-IHM08M1 schematic, version 3** — six-sheet schematic. Reviewed sheet 1 (power stage/L6398), sheet 2 (Hall/sensing/current protection), and sheet 3 (MCU pin assignment): https://www.st.com/resource/en/schematic_pack/x-nucleo-ihm08m1_schematic.pdf
3. **STMicroelectronics MB1367-G474RE-D01 NUCLEO-G474RE schematic** — PDF title identifies MB1367, G474RE variant, Revision D 01, dated 26-Sep-2025. Reviewed PDF page 1 for board identity and PDF page 5 (sheet 4 of 8) for CN7/CN10 Morphos connector routing: https://www.st.com/resource/en/schematic_pack/mb1367-g474re-d01-schematic.pdf
4. **Nanotec DB42S03 official product page** — nominal 24 V and 4000 rpm: https://www.nanotec.com/eu/en/products/636-db42s03
5. **Nanotec DB42S03 official one-page drawing** — Hall harness function/color labels; detailed Hall output electrical characteristics are not stated in the inspected drawing: https://www.nanotec.com/fileadmin/files/Datenblaetter/BLDC/DB42/DB42S03.pdf
6. **Nanotec DB42 product overview** — DB42S03 nominal power/current/peak current: https://www.nanotec.com/fileadmin/files/Baureihenuebersichten/BLDC_Motoren/Product_Overview_DB42.pdf
7. **ST STM32G474RE datasheet DS12288 Rev 6** — reviewed Table 12 for PA15/PB3/PB10 I/O structures and reset/debug notes, Tables 14–15 for absolute maximum and injection-current limits, and Table 17 for operating input-voltage ranges (PDF pp. 67–68 and 82–84): https://www.st.com/resource/en/datasheet/stm32g474re.pdf
8. **DB42-K2V41445 exact motor and encoder drawing** — TODO: obtain vendor documentation; do not reuse DB42S03 or DB42S02 electrical parameters.

## Evidence classification

- **Manufacturer documented:** supported operating ranges, board jumper functions and nominal motor specs.
- **User reported:** equipment ownership, wiring completed, blink test successful and later visual inspection.
- **Photo visible:** board stack, Hall wiring, motor phases, alligator-clip connection, front of supply.
- **Measured on physical equipment:** **not yet recorded here**. Do not mark a connection safe without actual checks.

For hardware changes, retain date, revision, measurement and test operator in the G0–G3 verification log.

The four ST PDFs above were obtained locally and inspected for this review.
The IHM schematic itself says “version 3” but does not state MB1191-C01 or
Rev C; correspondence between that schematic and the user's reported
installed revision has **not** been established. The MB1191-C01 / Rev C
identification and current-production status remain user-reported.

The schematic traces establish documented net/contact relationships, not the
installed board's solder-bridge population, jumper position, connector
continuity, logic levels, reset response, or safety behavior. See
`firmware_pin_mapping.md` for signal-by-signal classifications and blockers.

## M7 power-path evidence gap

The M7 worksheet requires a source-by-source trace from the MB1367
ST-LINK/USB input through the exact board power-selection components to
CN7-18 and the IHM08M1 J3-4 Hall-supply contact. The MB1367 schematic and
UM1996 links above are the controlling references, but their relevant
power-path pages and reverse-current behavior were not available for
independent reinspection during M7. The existing schematic contact
association is not evidence that USB powers J3 in the current jumper
configuration. Record the path and permitted source ranges from the exact
official documents before any USB-powered Hall-supply measurement.
