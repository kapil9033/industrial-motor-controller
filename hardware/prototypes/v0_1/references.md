# Manufacturer references and evidence hierarchy

1. **STMicroelectronics UM1996 Rev 4 (March 2024)** — X-NUCLEO-IHM08M1 user manual; architecture, J1/J16 terminal functions, jumper table and warning about J9: https://www.st.com/resource/en/user_manual/um1996-getting-started-with-xnucleoihm08m1-lowvoltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
2. **Nanotec DB42S03 official product page** — nominal 24 V and 4000 rpm: https://www.nanotec.com/eu/en/products/636-db42s03
3. **Nanotec DB42 product overview** — DB42S03 nominal power/current/peak current: https://www.nanotec.com/fileadmin/files/Baureihenuebersichten/BLDC_Motoren/Product_Overview_DB42.pdf
4. **NUCLEO-G474RE exact user manual/schematics** — TODO: confirm actual Nucleo model and revision before publishing pin map.
5. **DB42-K2V41445 exact motor and encoder drawing** — TODO: obtain vendor documentation; do not reuse DB42S03 or DB42S02 electrical parameters.

## Evidence classification

- **Manufacturer documented:** supported operating ranges, board jumper functions and nominal motor specs.
- **User reported:** equipment ownership, wiring completed, blink test successful and later visual inspection.
- **Photo visible:** board stack, Hall wiring, motor phases, alligator-clip connection, front of supply.
- **Measured on physical equipment:** **not yet recorded here**. Do not mark a connection safe without actual checks.

For hardware changes, retain date, revision, measurement and test operator in the G0–G3 verification log.
