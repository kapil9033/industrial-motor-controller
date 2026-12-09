# Manufacturer references and evidence hierarchy

1. **STMicroelectronics UM1996 Rev 4 (March 2024)** — X-NUCLEO-IHM08M1 user manual. Reviewed pages 4–7, 12, and 20 for power/jumper warnings, CN7/CN10 assignments, Hall/sensing functions, and SDK signal-polarity parameters: https://www.st.com/resource/en/user_manual/um1996-getting-started-with-xnucleoihm08m1-lowvoltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
2. **STMicroelectronics X-NUCLEO-IHM08M1 schematic, version 3** — six-sheet schematic. Reviewed sheet 1 (power stage/L6398), sheet 2 (Hall/sensing/current protection), and sheet 3 (MCU pin assignment): https://www.st.com/resource/en/schematic_pack/x-nucleo-ihm08m1_schematic.pdf
3. **STMicroelectronics L6398 datasheet DocID18199 Rev 4 (September 2015)** — reviewed pin description and truth table (PDF pp. 4–5), logic input thresholds and bias-current specifications (PDF p. 8): https://www.st.com/resource/en/datasheet/l6398.pdf
4. **STMicroelectronics MB1367-G474RE-D01 NUCLEO-G474RE schematic** — PDF title identifies MB1367, G474RE variant, Revision D 01, dated 26-Sep-2025. Reviewed PDF page 1 for board identity and PDF page 5 (sheet 4 of 8) for CN7/CN10 Morphos connector routing: https://www.st.com/resource/en/schematic_pack/mb1367-g474re-d01-schematic.pdf
5. **ST UM2505** — STM32 Nucleo-64 boards, including MB1367 power selection and JP5 (PWR): https://www.st.com/resource/en/user_manual/um2505-stm32-nucleo-64-boards-mb1367-stmicroelectronics.pdf
6. **Nanotec DB42S03 official product page** — nominal 24 V and 4000 rpm: https://www.nanotec.com/eu/en/products/636-db42s03
7. **Nanotec DB42S03 official one-page drawing** — Hall harness function/color labels; detailed Hall output electrical characteristics are not stated in the inspected drawing: https://www.nanotec.com/fileadmin/files/Datenblaetter/BLDC/DB42/DB42S03.pdf
8. **Nanotec DB42 product overview** — DB42S03 nominal power/current/peak current: https://www.nanotec.com/fileadmin/files/Baureihenuebersichten/BLDC_Motoren/Product_Overview_DB42.pdf
9. **ST STM32G474RE datasheet DS12288 Rev 6** — reviewed Table 12 for PA15/PB3/PB10 I/O structures and reset/debug notes, Tables 14–15 for absolute maximum and injection-current limits, and Table 17 for operating input-voltage ranges (PDF pp. 67–68 and 82–84): https://www.st.com/resource/en/datasheet/stm32g474re.pdf
10. **DB42-K2V41445 exact motor and encoder drawing** — TODO: obtain vendor documentation; do not reuse DB42S03 or DB42S02 electrical parameters.

## Evidence classification

- **Manufacturer documented:** supported operating ranges, board jumper functions and nominal motor specs.
- **User reported:** equipment ownership, wiring completed, blink test successful and later visual inspection.
- **Photo evidence:** the user reports photographs were reviewed externally; they are unavailable in this workspace and were not independently reviewed here. No photographic verification is claimed.
- **User-reported measurements:** unpowered HIN/LIN resistance readings are
  recorded in `firmware_pin_mapping.md`; they were not independently
  witnessed and do not establish safe logic levels or gate response.

For hardware changes, retain date, revision, measurement and test operator in the G0–G3 verification log.

The cited ST PDFs were obtained locally and inspected for this review.
The IHM schematic itself says “version 3” but does not state MB1191-C01 or
Rev C; correspondence between that schematic and the user's reported
installed revision has **not** been established. The MB1191-C01 / Rev C
identification and current-production status remain user-reported.

The schematic traces establish documented net/contact relationships, not the
installed board's solder-bridge population, jumper position, connector
continuity, logic levels, reset response, or safety behavior. See
`firmware_pin_mapping.md` for signal-by-signal classifications and blockers.

## M7.2 power-path evidence gap

The candidate topology is ST-LINK USB VBUS -> U5V -> MB1367 JP5 (PWR) source
selection -> board 5 V/E5V distribution -> CN7-18 -> IHM J3-4 (+5V), subject
to the actual JP5 and applicable bridge configuration. JP6 is the IDD
measurement link, not the source selector. This is not yet a verified
component-level path: official ST PDF retrieval timed out, so the exact
intervening protection/switch circuitry, source limits, reverse-current
behavior, and jumper contacts were not rechecked. Do not power the board on
this candidate route alone. Confirm it from MB1367 Rev D01 and UM2505, then
record the as-found power-selection state before any approved test.
