# M2 manufacturer protection review — 2026-11-30

Scope: documentary review, existing assembly retained; supply reported off, keep disconnected. No activation authorization or hardware change.

Sources:
- ST UM1996 Rev 4, section 4.1.2, figures 9 and 12–15, table 7: https://www.st.com/resource/en/user_manual/dm00251088-getting-started-with-x-nucleo-ihm08m1-low-voltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
- ST L6398 DocID18199 Rev 4, tables 1, 2, 6, 7: https://www.st.com/resource/en/datasheet/l6398.pdf (truth-table page visually checked).
- ST AN4277, PWM shutdown: https://www.st.com/content/st_com/en/technical-documents/an4277-how-to-use-pwm-shutdown-for-motor-control-and-digital-power-conversion-on-stm32-mcus-stmicroelectronics.html
- ST RM0440: https://www.st.com/resource/en/reference_manual/rm0440-stm32g4-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf (search excerpts only; full timer routing not reviewed in this pass).
- Nanotec DB42S03: https://www.nanotec.com/eu/en/products/636-db42s03 (technical data inspected; linked one-page PDF image unavailable, commutation mapping not established).

Findings and disposition:
B01: UM1996 describes hardware comparator fault into timer BREAK, a CPU-independent reaction when correctly configured. This is not an independent all-condition gate inhibit; L6398 pin list lacks separate shutdown. No claim that an interposer or replacement is mandatory before qualified assessment of existing circuitry. G1-03 remains open.
B02: L6398 table 2 confirms logical polarity and interlocking, including both outputs low for conflicting requests. Existing logical all-off representation is consistent. Installed bias, startup, fault idle and AF route still open.
B03: L6398 internal dead time is nominal 320 ns (225–415 ns under table 6 specified conditions). Not a measured power-stage dead time or proposed timer setting.
B04: UM1996 table 7 nominal board OCP 30 A, active-low feedback; section 4.1.2 describes comparator-to-BREAK. Actual fitted route, threshold, motor protection and dynamic behavior remain open. No intentional short or fault injection.
B05: Nanotec published rated 24 V, 1.79 A, 4000 rpm; peak 5.4 A, line-line resistance 1.5 ohm and inductance 2.1 mH. Nameplate data only, not operating limits or startup settings. Motor PDF visual retrieval failed; phase/Hall relationship and peak duration unresolved.
B06: Reset, halt, brownout, partial-power and fault response remain open.
B07: UM1996 confirms current sensing and configurable topology; no verified installed gain/offset/ADC synchronization. Actual acquisition and calibration pending.
B08: Existing portable control and non-actuating target; real motor startup/stop and speed integration pending.

Decision: retain all eight G1 entries open. No new build, simulation, photograph or archive requested. Next substantive evidence is revision-specific ST confirmation of comparator/BREAK route and safe output behavior, and Nanotec motor commutation documentation, followed by qualified design assessment and suitable measurement access. No automatic release on manufacturer reply. DMM alone cannot establish dynamic evidence. No flash, wiring or power changes.

Manufacturer inquiry drafts (not sent):
ST: For NUCLEO-G474RE MB1367-G474RE-D01 and IHM08M1 MB1191-C01 Rev C, please identify applicable schematic revision, supported hardware fault route, OCP threshold/topology and documented inactive gate behavior during reset, halt, loss of MCU supply and fault. Is an independent inhibit available with the stock assembly? Please provide supported reference configuration and validation procedure.
Nanotec: For DB42S03, please provide phase-to-Hall timing diagram with wire identities, viewing direction and electrical-angle convention, sensor supply/output type, pole pairs, current rating convention and peak current duration. No inferred mapping.
