# Phase 15B.0 — Non-actuating safe-output contract

Date: 2026-11-30. Source baseline: 860eaf31d9811f2b76b9702a6ccf5341ffb5853e.
Disposition: DESIGN_COMPLETE; implementation and new tests pending; physical initialization HOLD.
This is a software contract, not an electrical safety claim or authorization to flash.

## Existing interface review

Reviewed AGENTS.md, PROJECT_CONTEXT.md, docs/phase_15a_tim1_safety_audit.md,
firmware/motor_control/motor_backend.{h,c}, firmware/target/stm32g474re/stm32_motor_backend.c,
firmware/include/platform_interfaces.hpp and tests/test_motor_backend.c.

| Requirement | Evidence / gap |
|---|---|
| Caller-owned per-motor context | Existing context and backend_data; caller serializes access. No new context API required. |
| Explicit unavailable result | STM32 stub returns UNSUPPORTED for valid arguments and INVALID_REQUEST for missing required pointers. Keep unchanged. |
| Unknown physical state | Context starts UNKNOWN; init and disable success alone do not set DISABLED. Retained confirmed_state is historical, not current evidence. |
| Fault containment | Hardware fault latches and blocks apply; no reset API. Existing mock tests cover reported fault and independence. |
| Disable after partial initialization | Generic disable currently requires init OK; a failed init may leave a real future device in an uncertain condition. Contract must permit best-effort disable on a bound context even if init fails, with no claim of success unless callback confirms operation result. |
| Status validity | Failed status query preserves old confirmed_state; no separate freshness flag. A previously observed DISABLED can be mistaken for present state. Add a separate validity indicator, not a second motor-state enum. |
| Execution failure | Generic apply can be retried after execution failure; no separate inhibit for uncertain execution. Require sticky software dispatch inhibit after a dispatched operation fails or reports uncertain status. |
| Fault reporting | get_status currently ignores output error/state on failure, even if explicit callback return is HARDWARE_FAULT only via record(); define callback contract: on failure output parameters are untrusted, fault must be reported as result HARDWARE_FAULT. |
| Software vs physical ownership | IPwm::force_disabled() returns void and has no confirmation channel; it is not evidence of physical shutdown. Leave C++ interface unchanged pending integration design. |

## Proposed minimal extension (Phase 15B.1, host-only)

Reuse existing operations table, result/error enums, confirmed_state and fault_latched.
Add two distinct per-context booleans: status_valid (fresh observation since last
potential state change) and dispatch_inhibited (sticky software lockout).
Do not introduce a parallel safe-output driver or a hardware permit API.

- Fresh context: UNKNOWN, status_valid=false, dispatch_inhibited=false, not initialized.
  This is not permission to actuate; generic mock dispatch still requires successful init.
- Clear status_valid before invoking init/apply/disable or status query; set true only on
  successful status query returning a recognized DISABLED or ACTIVE with error OK and no
  fault/inhibit ambiguity. UNKNOWN is not a valid confirmation. Preserve last observed state
  on failure; reported hardware fault sets FAULT as a fault classification, not proof of off.
  status_valid is a local observation-validity flag, not a time guarantee or electrical proof.
- On a dispatched init/apply/disable/status failure (including unsupported, invalid result,
  or malformed status), latch dispatch_inhibited. Also latch it on UNKNOWN status or hardware
  fault. Invalid caller input rejected before dispatch does not by itself latch.
- A bound context may request disable even when uninitialized or inhibited; no callback
  success means no disable success. Successful disable never clears lockout or confirms
  DISABLED. Status may be queried on initialized inhibited contexts for diagnostics; never
  permit apply/init retry while inhibited. No reset/rearm API in this phase; context_init is
  fresh storage only, never a recovery mechanism.
- Keep fault_latched distinct from software dispatch_inhibited; return existing
  EXECUTION_FAILURE when blocked by software lockout, HARDWARE_FAULT for hardware fault.
  A status query may update historical observations but must not clear either latch.
- A successful init for a mock does not authorize actual hardware. Current STM32 callbacks
  remain unsupported, no hardware operations, GPIO, PWM, or target linkage.
- Caller owns context/storage/operations lifetime and serialization. Future manager owns
  motor/controller registration and resource exclusivity. No global mutable motor state.

## Host acceptance plan (not executed in this design phase)

Extend tests/test_motor_backend.c, keeping original CTest target. Update existing retry
expectations intentionally: after a dispatched failure use a separate fresh mock fixture
rather than reinitializing a failed live instance. Test:
1. Fresh context and init success cannot claim physical disabled; status UNKNOWN invalid.
2. Successful mock status DISABLED, then failed status, keeps historical value but invalidates observation.
3. Successful apply or disable invalidates prior status; only a new valid observation can update it.
4. Failed init remains uninitialized and inhibits retry/apply; bound disable can be attempted.
5. Failed apply/disable/status latches inhibit, prevents later dispatch even if status succeeds.
6. Hardware fault remains sticky and cannot become ACTIVE; disable still callable.
7. Invalid request/motor ID and NULL pointers never dispatch; missing callbacks rejected.
8. Two contexts isolate latches and status validity; zero duty is still not disable.
9. STM32 stub unsupported, never initialized, status UNKNOWN; bound disable returns unsupported.
10. No new MMIO or production target linkage; existing C++ and Python regression tests pass.

Run cmake --preset host-debug; cmake --build build --parallel;
ctest --test-dir build --output-on-failure; python3 -m unittest discover -s tests -p test_motion_model.py.
Record exact output and commit in PROJECT_CONTEXT.md. No new tests executed for 15B.0.

## Build-only target evidence plan

Separately build existing inverter_protection and six_step_control targets with the complete
Arm GNU Toolchain specified in AGENTS.md, separate build directories, without modifying or
flashing firmware. Record compiler version, source commit, ELF hash, map, size, undefined
symbols and disassembly; compare startup and register writes with Phase 15A.
Review any additional writes or calls rather than assuming absence of PWM. This is static
binary evidence only, not hardware readback. Existing target READMEs contain build commands.
No target build was executed here.

## Physical implementation prerequisites (still HOLD)

A qualified reviewer must establish exact board revision and populated routes, electrical
levels and bias at driver pins, independent hardware inhibit and trip/latch, reset/boot/halt/
fault/partial-power behavior, actual gate response, approved instrumentation and procedure,
and reviewed timer off-state, polarity and protection requirements. The Phase 15A audit
and gate_driver_safety_checklist.md remain authoritative for unresolved physical gaps.
Do not select register values, enable GPIO AF, configure PWM/BREAK, flash or energize.
Keep Jesverty disconnected and preserve M9 firmware. A software lockout is not an independent
hardware inhibit and cannot guarantee physical shutdown.

## Disposition

Phase 15B.0 design acceptance complete. Next: Phase 15B.1 host-only contract hardening
and regression tests; then Phase 15B.2 build-only target evidence collection.
Physical Phase 15B remains HOLD. C/C++ integration remains unresolved before Phase 16.
