# G1 evidence

Put approved evidence in the folder matching the G1 item in the
[inverter protection checklist](../../../../firmware/target/stm32g474re/inverter_protection/README.md):

- `G1-01-board-revision-routes`
- `G1-02-driver-safe-off`
- `G1-03-inhibit-fault-path`
- `G1-04-current-measurement-protection`
- `G1-05-hall-phase-mapping`
- `G1-06-timer-polarity-deadtime`
- `G1-07-bench-operator-controls`
- `G1-08-release-authorization`

Name files with the G1 ID. Note the setup/revision, method, result, and
verification date if known. A date is provenance, not automatic expiry; if
unknown, say so and record the user's setup-continuity confirmation.

Only commit material approved for this repository. Keep sensitive or large
raw captures in controlled storage and record a safe reference or file hash.
Adding evidence here does not itself close a checklist item or release G1.
