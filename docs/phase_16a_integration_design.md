# Phase 16A — Host-only commutation integration design

2026-11-30. Reviewed source at 82a9b267190b219b8f7a9bc845f19cc5a0115d3d. Physical Phase 15B and G1 HOLD remain.

## Architecture decision

Keep existing C++ HallDecoder / SixStepCommutator / SixStepDrive as the single portable commutation decision path; reuse C motor_execution_request and motor_backend contracts. Do not repair or compile the four incomplete C drafts (commutation_mapping.c, commutation_command.c, hall_commutation.c, commutation_coordinator.c); they contain missing headers, invalid file-scope blocks, inconsistent types and invented mappings. Preserve for history until an explicit cleanup task. Do not guess physical Hall-to-phase alignment.

Actual SixStepCommutator::is_valid_table currently rejects only fully all-off entries, allowing malformed phase patterns; start accepts missing PWM configuration and set_direction treats an invalid enum as reverse in output_for. Reconfiguration or failed start while Active can leave software state inconsistent with commanded all-off. Existing tests include an example starting without PWM settings. These are portable model gaps, not evidence of physical activation. Address them in a separate host-only hardening task before the request bridge.

## Boundary and semantics

Use a pure C++ adapter in application layer for request construction in a subsequent host-only phase. It must not call backend callbacks or configure hardware. Accept a serialized snapshot of drive state, fault, commanded pattern and duty, and explicit nonzero motor ID; no default mapping. Require Active, no fault, valid pattern, finite duty and explicit simulation authorization. Output a validated C request or an explicit no-request result; all-off is a separate disable intent, not an execution request. Never treat generic status_valid as physical authorization. Frequency belongs to configuration, not the duty request; defer backend frequency contract. No production table or real DB42S03 phase alignment inferred. Use synthetic fixtures only. Direction enum, motor/controller identity and resource ownership must remain explicit.

Phase roles derived only from already-defined logical pattern semantics, not from observed Hall sequence. Require one source, one sink, one floating phase; reject conflicting or incomplete patterns. Convert normalized duty to permille with documented rounding and bounds; preserve zero as valid numeric duty rather than implicit disable. Do not expose a path to actual backend dispatch in Phase 16B.0. Later mock-only coordinator must preserve disable failures, hardware fault and dispatch lockout, never reinitialize live contexts to clear faults, and maintain per-instance state. C++ and C state are distinct observations, not proof of hardware safety.

## Next implementation checkpoint: Phase 16B.0 portable model hardening

Review and tighten existing C++ table validation, direction validation and start/reconfiguration lifecycle invariants. Require valid PWM configuration before software Active; reject invalid directions and malformed table patterns; ensure failed start or configuration cannot leave Active with stale command. Maintain fault latch behavior and adjust synthetic tests including missing PWM. Add regression cases for all failures and two independent drives. Root host tests only; no target CMake or MMIO changes; no new real motor mapping. Then local host build and tests before adapter implementation. No flash or hardware connection. Update PROJECT_CONTEXT.md.

Subsequent Phase 16B.1: pure request adapter and host tests. Phase 16B.2: mock-only coordinator, after adapter verification. Physical integration remains HOLD.
