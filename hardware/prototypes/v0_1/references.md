# Manufacturer references and evidence hierarchy

1. **STMicroelectronics UM1996 Rev 4 (March 2024)** — X-NUCLEO-IHM08M1 user manual; architecture, J1/J16 terminal functions, jumper table and warning about J9: https://www.st.com/resource/en/user_manual/um1996-getting-started-with-xnucleoihm08m1-lowvoltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
2. **STMicroelectronics UM2505** — STM32G4 Nucleo-64 boards, including the MB1367 family. Obtain the revision applicable to MB1367-G474RE-D01 and use its board schematic for connector routing: https://www.st.com/resource/en/user_manual/um2505-stm32g4-nucleo64-boards-mb1367-stmicroelectronics.pdf
3. **Nanotec DB42S03 official product page** — nominal 24 V and 4000 rpm: https://www.nanotec.com/eu/en/products/636-db42s03
4. **Nanotec DB42 product overview** — DB42S03 nominal power/current/peak current: https://www.nanotec.com/fileadmin/files/Baureihenuebersichten/BLDC_Motoren/Product_Overview_DB42.pdf
5. **DB42-K2V41445 exact motor and encoder drawing** — TODO: obtain vendor documentation; do not reuse DB42S03 or DB42S02 electrical parameters.

## Evidence classification

- **Manufacturer documented:** supported operating ranges, board jumper functions and nominal motor specs.
- **User reported:** equipment ownership, wiring completed, blink test successful and later visual inspection.
- **Photo visible:** board stack, Hall wiring, motor phases, alligator-clip connection, front of supply.
- **Measured on physical equipment:** **not yet recorded here**. Do not mark a connection safe without actual checks.

For hardware changes, retain date, revision, measurement and test operator in the G0–G3 verification log.

The ST manual URLs above were not reachable from the review environment on
2026-11-27. No ST schematic/manual content beyond the existing repository's
UM1996 citations has been verified in this review.

The user identifies the installed X-NUCLEO-IHM08M1 as MB1191-C01 / Rev C and
reports this as the current production revision. Obtain the matching official
schematic and confirm its document revision against the board before using it
for signal mapping.
