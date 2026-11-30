# Phase 23B — Requirements-to-test traceability

Scope: existing prototype host evidence at f96be98, reported clean build. IDs below are provisional verification labels, not formal industrial safety requirements or exhaustive coverage.

| ID | Prototype requirement | Existing test / evidence | Status |
|---|---|---|---|
| SW-01 | Portable motor math and motion model | host_motor_tests; test_motion_model.py | Host PASS |
| SW-02 | Hall validation and telemetry | hall_diagnostics_tests; six_step_drive_tests | Host PASS |
| SW-03 | Valid commutation roles, PWM prerequisite, lifecycle | six_step_drive_tests | Host PASS |
| SW-04 | Request bounds, identity, backend failure latch | motor_backend_tests | Host PASS |
| SW-05 | Pure adapter, no implicit zero-duty disable | execution_request_adapter_tests | Host PASS |
| SW-06 | Mock dispatch, disable fallback, sticky inhibit | mock_motor_coordinator_tests | Host PASS |
| SW-07 | Unique logical resource, group/independent stop | multi_motor_manager_tests | Host PASS |
| SW-08 | Typed sensor metadata, freshness and replay checks | sensor_registry_tests | Host PASS |
| SW-09 | Peripheral veto and group disable | peripheral_supervisor_tests | Host PASS |
| SW-10 | Command identity, replay, silent motor expiry | system_scheduler_tests | Host PASS |
| SW-11 | Bounded diagnostic log and stop record | system_diagnostics_tests | Host PASS |
| SW-12 | Integrated nominal/timeout/obstacle/replay | scenario_nominal, scenario_timeout, scenario_obstacle, scenario_replay; user CSV | Host PASS |
| TG-01 | Non-actuating target static behavior | Phase 15B.2 historical audit; Phase 23 fresh evidence | Static PASS (fdc1f34 artifacts) |
| HW-01 | Independent physical inhibit and fault response | gate_driver_safety_checklist.md | HOLD |
| HW-02 | Electrical/current/thermal/regen qualification | docs/safety.md | HOLD |
| HW-03 | Motor alignment, mechanical and load safety | Phase 18 prerequisites | HOLD |

Host PASS means the named suite passed per user log, not exhaustive requirement satisfaction. No physical safety claim. Missing formal requirements, WCET, authentication, durable diagnostics, autonomous watchdog, calibrated sensing, actual multi-controller transport and HIL remain backlog.
