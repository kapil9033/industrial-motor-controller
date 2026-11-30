# Next engineering milestone — G1 review handoff

Offline CTest milestone: 24/24 user-reported at 8244f582aa58367a15f92046c82ecf35f4757b3b. No hardware authorization. The remaining project is not completed by this milestone.

## Evidence needed next (documentation only)

- Exact installed NUCLEO and inverter board markings and official revision-matched schematics; verify applicability, do not assume interchangeability. Existing inventory identifies MB1367-G474RE-D01 and reported MB1191-C01 Rev C.
- Qualified power-electronics reviewer to assess independent gate inhibit, startup/reset/fault/brownout/partial-power behavior and protection design. Existing L6398 input polarity makes absence of independent inhibition a blocker.
- Confirm availability of appropriate rated instruments and reviewer-approved procedure. Existing DMM is insufficient for transient verification. Do not improvise powered measurements.
- Exact motor/encoder documentation, phase-to-Hall alignment evidence and load/guard/brake requirements. No inferred motor settings.

Keep Jesverty disconnected; no changes to wiring, jumpers, firmware or power. This is a review handoff, not a test procedure.

## Subsequent dependencies

1. Qualified G1 design/review and acceptance of all eight evidence groups in qualification_register.json.
2. Non-actuating target adapter design and verification, with separately approved physical steps only after prerequisites.
3. Controlled single-motor commissioning, then current/speed/position qualification and HIL.
4. Multi-axis physical integration, application-specific load retention and sensor integration.
5. Actual industrial communications, live commissioning and security/timing verification.
6. Product qualification and release, including applicable safety and EMC requirements.

Actual ordering of independent software work can be revisited; none of these milestones are claimed complete. No new phase numbers are required until a scoped task is chosen.
