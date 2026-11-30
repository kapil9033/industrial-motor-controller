# Phases 33–38 — Hardware readiness and portable profiles

Source baseline: 1be80e6f3b4390b1c10b08ee9240d68960c69cac. User reports 22/22 CTest pass, full script evidence not supplied. Reviewed AGENTS.md, architecture.md, safety.md, gate_driver_safety_checklist.md, inventory.md, existing DB42S03 Hall profile and Phase23C static audit. No new manufacturer source or physical measurement. Inventory values are repository-reported.

## 33 — Readiness and protection requirements
G1 remains HOLD. Current non-actuating artifacts have a historical static audit, not a working PWM backend. L6398 input polarity, independent inhibit absence, unresolved installed schematic applicability, transient startup/fault behavior and ADC calibration remain blockers. No electrical experiments authorized. The qualification register lists eight open evidence groups; a qualified engineer must define and accept test procedures and hardware mitigation. DMM alone cannot establish transient gate behavior.

## 34 — Portable motor profiles
Optional voltage/current/speed, pole pairs and feedback data; no guessed pole count, encoder resolution or phase alignment. Existing observed DB42S03 Hall sequence reused. Encoder model remains incomplete. Profile completeness is structural only.

## 35 — Board/inverter capability profiles
Record reported board/revision and inventory values separately. One logical channel for current bench is a planning choice, not a verified timer allocation. Hall interface flag describes documented interface presence; encoder flag false means not declared for this plan, not silicon inability. Inverter range/rating from inventory only, not safe settings.

## 36 — Compatibility screen
Check declared feedback capability and coarse nominal voltage/current consistency. Reject invalid/incomplete data; NominalMatchOnly is never authorization. Comparing nameplate quantities is not electrical design validation: RMS conventions, thermal limits, transient ratings, signal levels, control mode and energy handling require separate qualification. No enable API.

## 37 — Multi-axis planning
Validate up to eight logical axes, unique IDs and controller/channel ownership, consistent board descriptor per controller, per-axis nominal screen. Four-axis synthetic regression over two controllers. No physical resource allocation, simultaneous control, wiring or firmware integration.

## 38 — Qualification evidence and acceptance
Machine-readable open requirement register and host profile regression. No requirement automatically passes from host test. Actual qualification remains blocked. Tests are host-only and profiles not linked into STM32 targets. Run existing verification script; expect 23 CTest, five motion tests, four repeatable traces and diagnostic summary.

Next checkpoint: record local results, review G1 with qualified power electronics engineer, obtain exact board documentation and instrument access. Then decide whether separately authorized hardware design/review or additional offline implementation is justified. Do not silently release G1 or Phase18. No flash, wiring or motor supply changes.
