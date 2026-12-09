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

## Follow-up review of operator technical breakdown

Visually inspected official DS12288 Rev6 table13 printed pp73–74 and IHM08M1 schematic v3 sheets1–3 (https://www.st.com/resource/en/schematic_pack/x-nucleo-ihm08m1_schematic.pdf, https://www.st.com/resource/en/datasheet/stm32g474re.pdf). MCU capability confirmed PA6 TIM1_BKIN AF6, PA11 TIM1_BKIN2 AF12, PB14 TIM1_CH2N AF6 and PB15 TIM1_CH3N AF4. These are datasheet capabilities, not configuration instructions or installed connectivity proof. Shared timer/net paths are not independent redundant shutdown. Sheet1 10k resistors are gate-source side, not proof of HIN/LIN reset bias; prior LIN near ground is inconsistent with assuming a pull-high. Sheet2 separates adjustable CURRENT REF/CPOUT circuit from three-shunt BKIN comparator path; sheet3 also separates their routes. Do not equate reference adjustment with independent motor OCP. NTC analog feedback does not establish hardware thermal trip. No hardware modifications proposed.

Nanotec operator-supplied four pole-pair, open collector, wire colors and Hall offset assertions remain unverified. Product page confirms ratings but official one-page PDF screenshot again failed; no commutation table extracted. Existing measured sequence 6,2,3,1,5,4 logical forward remains authoritative for recorded wiring only; supplied example sequence must not replace it without bit order/direction/phase evidence.

## User-reported verification update — record entered 2026-12-07

Individual check dates were not supplied. The user confirms the testbench
hardware setup has not changed since these checks and considers them valid
for the current setup; the record date is not a validity cutoff.
The user reports that J1 wiring/insulation was checked/addressed, J9 was
confirmed OPEN, JP1/JP2/JP3/J5/J6 were checked (individual positions were not
provided), and DB42S03 plus L6398/IHM08M1 ratings were reviewed against
manufacturer datasheets. The user also reports physical Hall/phase mapping
verification, reflected in the profile's qualified flag. These reports do not
provide a detailed measurement or calculation record and do not close any
complete G1 evidence group. Current-sense ADC calibration, verified current
limits and protection, installed BKIN route/dynamic response, independent
inhibit, driver-side safe-off waveforms, approved deadtime, and release review
remain open. G1 remains HOLD.

The repository defines the listed G1 evidence groups but no formal G2/G3
sign-off criteria. Do not treat those labels as additional authorization
without an approved project definition.

Refined inquiries (not sent): ST: request revision-specific schematic and fitted routing, actual HIN/LIN reset/brownout/partial-power bias evidence, distinction between CPOUT and BKIN thresholds, worst-case end-to-end fault turn-off delay and idle state, whether any independent inhibit exists, validated reference configuration. Nanotec: request exact revision connector/wire identities, Hall supply/output topology and pole count, shaft-end CW/CCW convention, phase-to-Hall truth table and Hall edge versus phase and line-line back-EMF offset with polarity convention, current rating and peak duration. All G1 entries remain open; no activation, no new test or firmware change. User claims treated as proposed evidence, not manufacturer confirmation.

## Motor drawing received

Operator uploaded DB42S03 drawing rev4 (2014-10-24), visually inspected page 1. Manufacturer phase/Hall chart, wire identities and four pole pairs now documented; supersedes earlier unavailable drawing and unknown pole-count statements. Installed correspondence and protection remain open. See [datasheet review](db42s03_datasheet_review.md). No G1 entry closed.
