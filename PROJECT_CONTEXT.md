# Industrial Motor Controller — Project Context & Handover

> **Purpose:** Persistent project memory for ChatGPT, Continue, Codex, and developers.
>
> **Last updated:** 2026-12-16  
> **Status:** B1–B3 functional milestones operator-reported complete; B4 next. Full G1 hardware qualification remains open.
>
> **Important:** This document is reconstructed from the project conversation history available at the time of writing. It is not a verbatim export of every historical prompt, source file, test log, or measurement. Treat user-reported test results as reported evidence until independently checked against the repository, build output, or hardware.

---

## Current bench status — 2026-12-16

Source reviewed: bench/motor-run-first-spin at b811486699918a29a6d49d819f293ef1ebe74692. B1 first rotation and B2/B3 completion are operator-reported; source implementation inspected. Fresh host/target logs and bidirectional measurement records were not supplied for this review.

- B1: Hall-commutated first spin reported (15% configured duty, 5000 ms run limit, 1000 ms stale-Hall limit).
- B2: direction selection via `SET DIR FWD|REV`; bench reverse table uses forward[(i+3)%6], leaving the legacy profile reverse table unchanged. Physical CW/CCW labels are not assigned.
- B3: runtime RAM settings via BenchConsole, CONFIG, DEFAULTS, SET MODE RUN/SWEEP/HOLDn, SET DUTY, SET RUNMS, SET STALEMS, SET STEPMS; settings latched at START, changes rejected while driving. Boot defaults restored on reset. Duty ceiling enforced by parser and adapter. RPM magnitude telemetry is available; not a calibrated speed loop. Parser tests exist and are registered; fresh execution not independently verified.
- Current scope: functional experimental bench prototype, NOT a qualified drive. G1 is an open hardware qualification gate, not a blocker on offline development or a denial of already reported motor motion. Default diagnostic image remains output-disabled. No new physical test authorization is implied by documentation or a START command.
- B4 next: qualified single-shunt current feedback (R44 / candidate PC1 route), sampling window, calibration and protection evidence; independent inhibit, overcurrent trip threshold/response, bus/regen, reset/halt/watchdog and guarding remain open. No higher duty, longer run, reversal under motion or loaded operation is authorized by this milestone record.
- B2/B3 residual regression work: duplicate START currently reconfigures and restarts the run timer; busy check is not standstill confirmation; invalid command during sweep does not clear sweep_active; sweep/hold use step counts rather than RUNMS and bypass executor active-state tracking. current_feedback_qualified currently reflects waived sensors_ready in output builds, not calibration. Correct these and add host lifecycle tests before expanding powered scope.
- B5: current/speed closed-loop integration after B4; B6: qualified continuous operation; B7: multi-motor integration.

Authoritative current status: [PROJECT_CONTEXT.md](PROJECT_CONTEXT.md); actual target commands: [motor_run_test README](firmware/target/stm32g474re/motor_run_test/README.md). Historical phase prompts and HOLD statements describe their original evidence scope; do not restart completed work or interpret them as current project-wide development prohibitions. The qualification register remains unchanged until actual evidence is accepted.

---

## Historical checkpoint archive (through 2026-12-10)

## Timer-triggered idle ADC verification — prior checkpoint (2026-12-10)

- Operator marked all five verification checklist items complete (including host tests, target build and diagnostic download); no individual CTest output supplied. Live snapshot: idle burst status/restored=1/1, count=1024, min/max/mean=4/6/5 codes, min/max readout interval=782/816 CPU cycles (48.875/51.000 us at nominal HSI16), interval_errors=0, CFGR=1312 (0x520), CR2=10784 (0x2A20). Confirms reported finite timer-triggered idle diagnostic acquisition and restoration, not exact aperture timing or energized current validity.
- Normal raw observer resumed: samples=129965, frames/stats count=32491, raw ranks=2161/6/2148, min=2158/3/2145, max=2164/7/2151, max interval=898 us, timing_invalid=0, raw_valid=1, sample age=431 us, ADC ready=1/failed=0. Hall valid/mapping valid=1/errors=0; TIM1 init=1/failure mask=0, AF1=1, BIF=0, executor table configured=1, phase GPIO analog=1, MOE=0, runtime armed=0, feedback qualified=0, PWM synchronized=0 (normal raw observer).
- No repeat of prior diagnostic tests required absent regression. Next milestone is physical current measurement and protection qualification by a suitably equipped reviewer: verify installed current route, gain/offset and usable energized sampling window, trip route/threshold/delay and independent shutdown, reset/halt/partial-power behavior and guarding. Idle mean is not a calibration coefficient. No software-only change can close these hardware evidence gaps. G1 HOLD remains; no physical output or new firmware changes in this evidence update.

---

## Timer-triggered idle ADC diagnostics — prior checkpoint (2026-12-10)

- Added finite output-disabled 1024-sample ADC1 PC1/channel7 burst using existing TIM1 update TRGO; ST CMSIS G474 and LL ADC header encodings checked (https://github.com/STMicroelectronics/cmsis-device-g4/blob/master/Include/stm32g474xx.h and https://github.com/STMicroelectronics/stm32g4xx-hal-driver/blob/master/Inc/stm32g4xx_ll_adc.h). Nominal 20kHz, 47.5 ADC sampling cycles at 8MHz; no proven settling/aperture. Requires analog phase GPIOs, MOE/AOE off, active-low external BREAK route and no BIF. No compare, phase GPIO or BREAK changes. Bounded timeout/overrun/sequence/interval checks, stop and restore ADC and CR2, then normal raw polling. New host statistic tests and appended debugger fields. No motor current calibration inferred from idle mean. Existing single-shunt scalar calibration helper retained; no control dispatch.
- Verification: host CTest and existing ADC-ON diagnostic target build; approved download only with motor supply disconnected. Let startup run without stepping, one snapshot. Expected idle_adc_burst_status=1, restored=1, count=1024, interval_errors=0, nominal interval 800 CPU cycles, CFGR=0x520, CR2=0x2A20; raw ADC resumes, initialization_ok=1, BIF=0, phase_gpio_analog_mode=1, MOE/runtime armed/current feedback qualified=0. Actual values may differ; failure codes in target README. Debugger halts distort timing. No repeated DMM/jumper tests.
- Host and target builds not executed here. Physical sampling-window qualification, actual gain/offset/current calibration, trip route/threshold/delay, inverter safe states, mechanical guarding and qualified reviewer remain open. No activation-ready implementation or physical authorization. G1 HOLD.

---

## BREAK startup correction verified — prior checkpoint (2026-12-10)

- Operator reports live snapshot after correction: initialization_ok=1, init failure mask=0, AF1 reset/configured/live=1, SR before BKE/after BKE/after CEN=0/0/0, BIF=0, PA6 high, timer mismatch=0, executor table configured=1, phase GPIO analog=1, MOE=0, runtime armed=0. Confirms register-level startup correction; does not establish physical overcurrent trip threshold, route continuity, response timing or safe inverter idle behavior.
- Hall state=1 valid=1 mapping valid=1 errors=0. ADC attempted/ready=1, failed=0, frames/stats count=40162, ranks=2161/5/2149, min=2158/4/2146, max=2164/7/2152, max interval=884 us, age=302 us, timing_invalid=0, raw_valid=1, synchronized=0, topology=2, feedback qualified=0. No repeated static measurements required. Host CTest summary remains unreported.
- Next: design and validate output-disabled timer-triggered ADC acquisition, with actual single-shunt sampling-window evidence and independent protection qualification before any motor power. Raw diagnostic timing cannot meet a 50 us PWM period. Do not equate timer-triggered idle sampling with qualified current feedback. G1 HOLD remains; no firmware change or physical authorization in this checkpoint.

---

## External BREAK route correction — prior checkpoint (2026-12-10)

- Operator reports consolidated verification checklist complete; no separate CTest summary supplied. Snapshot: samples=226860, ADC frames/stats count=56715, raw ranks=2160/6/2148, min=2158/2/2145, max=2165/7/2152, max observed interval=939 us, timing_invalid=0, sample age=343 us, Hall valid=1/errors=0. Raw diagnostic stability verified by reported data; asynchronous, not calibrated or cycle-synchronous.
- BREAK trace valid=1, AF1 reset=1/configured=0, SR before/after BKE=0/0, after CEN=0x80, PA6 high both checkpoints. ST AN4277 (https://www.st.com/content/st_com/en/technical-documents/an4277-how-to-use-pwm-shutdown-for-motor-control-and-digital-power-conversion-on-stm32-mcus-stmicroelectronics_asset/chunk-002-topic-an4277-break-implementation.html) documents inactive alternate-function path risk with active-low break. Restore external BKINE=1, check readback and fault on route/polarity mismatch. Keep output-disabled diagnostic phase GPIOs analog even if timer checks pass. No post-enable flag clearing, AF2 unchanged, output build flag unchanged. Exact installed physical trip response remains unqualified.
- Next: build and approved motor-supply-disconnected diagnostic download, one snapshot; expect AF1=1 and phase_gpio_analog_mode=1, MOE/runtime armed/current feedback qualified all 0. If BIF persists do not bypass; if clear, register initialization only passes. Host/target tests not run here. Hardware calibration, synchronized sensing and physical protection still pending. G1 HOLD.

---

## Consolidated ADC/BREAK evidence — prior checkpoint (2026-12-10)

- Reviewed ST schematic v3 sheets 1–3 screenshots: 1Sh connects SENS1/SENS3 to Vshunt_2 common shunt; Curr_fdbk2 via R48 PC1 is candidate scalar signal, not verified calibration. RM0440 indexed register description AF1.BKINE bit0; full reference PDF unavailable. Existing AF1=0 discrepancy recorded, no protection changes.
- Added bounded raw ADC min/max/frame timing statistics and host test; read-only startup BREAK checkpoints before/after BKE/CEN, appended debugger fields. No trigger or PWM routing changes, no qualified current feedback. Next single snapshot after host/target builds and approved USB-only diagnostic flash; no repeated DMM/jumper tests. Full physical current calibration, synchronized sampling and qualified shutdown remain pending. G1 HOLD, output flag unchanged. Tests not executed here.

---

## Single-shunt target diagnostic verification — prior checkpoint (2026-12-10)

- Operator reports local HEAD ea11bb7 and live target snapshot with installed_current_sense_topology=2, current_feedback_qualified=0, samples=128185, Hall valid/mapping valid=1 and errors=0, ADC ready=1 failed=0 frames=32046 raw_valid=1 age_us=426 synchronized=0, raw ranks 2160/5/2148. Consistent with prior DMM and ADC observations. Appended topology fields verified by reported runtime evidence; no new measurements needed. Host test execution not reported.
- TIM1 initialization remains rejected, mask=16, BIF=1, PA6 level=1, output=0, runtime armed=0. Next engineering task: source-level review of actual single-shunt feedback routing and BREAK configuration against revision-matched schematic and STM32 reference manual, without modifying protection or inventing calibration. Physical current feedback and synchronization unqualified; G1 HOLD remains.

---

## Single-shunt observation software — prior checkpoint (2026-12-10)

- Added hardware-independent scalar single-shunt observation profile and host test; rejects missing route/calibration/window evidence, unsynchronized/stale/future/saturated samples, invalid scale. No phase reconstruction or actuator interface. Existing three-shunt cascade retained. Target exposes installed topology=2 and current_feedback_qualified=0; raw ADC unchanged. Root README includes requested macOS OpenOCD/GDB cleanup and independent connection test.
- Next: run host tests and output-disabled target build; inspect appended topology fields after approved matching flash. Actual rank route, reference/gain/offset, synchronized sampling and BREAK cause remain open. No target activation, PWM changes, or physical authorization. Tests not executed here. G1 HOLD.

---

## Installed single-shunt topology — prior checkpoint (2026-12-10)

- Operator reports existing J5=1Sh, J6=1Sh, JP1=open, JP2=open, inspected with supplies disconnected. These match ST UM1996 Rev4 section 2.2 six-step jumper settings (official manual https://www.st.com/resource/en/user_manual/dm00251088-getting-started-with-x-nucleo-ihm08m1-low-voltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf). Text verified; PDF screenshot endpoint unavailable. Capacitor population and other jumper states not established by this report.
- Retain existing six-step hardware configuration. Three-shunt feedback assumptions are incompatible with installed single-shunt selection; zero PC1 is corroborated by DMM but exact signal routing and expected offset remain unverified. Next software work: explicit topology-specific observation/profile and host-only single-shunt feedback validation, preserve three-shunt path separately; identify actual current-sense route, scale, sampling validity and protection against manufacturer schematic before target integration. Do not treat raw ranks as three independent currents.
- BREAK initialization failure mask=16 remains unresolved; preserve protection and output disabled. G1 HOLD remains. No firmware or hardware changes authorized by this evidence update.

---

## Static ADC voltage comparison — prior checkpoint (2026-12-10)

- Operator reports DC measurements with motor supply disconnected: PA0/CN7-28=1.730 V, PC1/CN7-36=0 V, PC0/CN7-38=1.731 V, 3V3/CN7-16=3.300 V. Compared with prior raw codes 2163/6/2149 and assumed ADC reference 3.3 V, inferred voltages 1.743/0.0048/1.732 V agree approximately with DMM. Static raw voltage comparison passes at these points only; not precision ADC reference validation or phase-current calibration.
- PC1 near zero is corroborated by DMM, not merely a digital conversion artifact. ST UM1996 Rev4 (March 2024), section 2.2.1 Table 1 page 5 and section 4.1.2 Figures 13–15 page 11 reviewed visually: J5/J6 default 1Sh, JP1 bias and JP2 gain selection default open; J5/J6 select feedback routing. Section 2.2 describes distinct six-step and FOC hardware configurations. Source: https://www.st.com/resource/en/user_manual/um1996-getting-started-with-xnucleoihm08m1-lowvoltage-bldc-motor-driver-expansion-board-based-on-stl220n6f7-for-stm32-nucleo-stmicroelectronics.pdf
- Installed J5/J6 and JP1/JP2 positions not yet documented. Possible topology/bias mismatch with proposed three-shunt feedback configuration; no proof of failed amplifier or qualified sensing. Next: visually record existing jumper positions without changing them, all supplies disconnected; assess installed topology and feedback configuration before further ADC synchronization work. BREAK latch cause, calibration and protection qualification remain open. No firmware changes or power authorization. G1 HOLD.

---

## Raw ADC runtime observation — prior checkpoint (2026-12-10)

- Operator reports debugger reconnection issue resolved (exact remedy not documented). Latest debugger structure contains all four fields added in d04ba52. Snapshot: samples=242611, heartbeat=12, Hall mapping valid=1, Hall state=1 valid=1 errors=0, ADC attempted=1 ready=1 failed=0 frames=60652 raw_valid=1 synchronized=0 age_us=628. Raw ranks: 2163, 6, 2149. This establishes reported raw acquisition and stationary Hall decoding, not calibrated current accuracy or ongoing timing qualification.
- Rank 2 is near the lower ADC rail while ranks 1 and 3 are near midscale. Investigate static feedback voltages at documented MCU-side analog inputs PA0/CN7-28, PC1/CN7-36, PC0/CN7-38 and actual ADC reference under approved output-disabled diagnostic conditions; no motor power. Pin/phase assignment, amplifier offset and scale remain unqualified. Do not invent calibration or infer motor current.
- TIM1 init failure mask=16 (latched BREAK only at initialization), BIF=1, PA6 sampled high, MOE=0, runtime armed=0, executor table not configured. Cause/timing of BREAK remains unresolved; preserve latch and protection. G1 HOLD remains. Next: compare static ADC voltages, then design/verify synchronized acquisition and protection separately. No code change, flash or hardware action in this evidence update.

---

## Startup constructors / independent ADC — prior checkpoint (2026-12-09)

- Operator reports CPACR=0x00F00000, CFSR=HFSR=ICSR=0 after FPU correction and main loop samples=95001. Runtime evidence reported, not independently captured. Snapshot: initialization_ok=0, TIM1_SR=0x3009F (BIF set), BDTR=0x1C20 (MOE clear), GPIOA_IDR=0xA064 (PA6 high), timer mismatch=0, executor table not configured, Hall raw1 invalid/error1, ADC ready/failed/frames all zero. BREAK source and exact trigger time unresolved.
- Shared linker retains .preinit_array/.init_array; startup calls each after FPU/RAM initialization, before main. This addresses missing global HallDecoder construction. ADC observation initializes independently of motor readiness only in existing output-disabled diagnostic build, with its own clock checks. Added init failure bitmask, PA6 level, Hall mapping validity and ADC attempted fields. Existing BREAK remains latched; no physical activation or changes to output flag.
- Debugger undefined stop classification is distinct from confirmed prior NOCP fault; no local launch configuration tracked, cannot guarantee removal of IDE warning. Do not suppress real exceptions. New changes not built/flashed/tested here. G1 HOLD remains.

---

## FPU startup fault correction — prior checkpoint (2026-12-09)

- Operator debugging motor_run_test reported Default_Handler at startup line 71. GDB readings: CFSR=0x00080000 (NOCP), HFSR=0x40000000 (FORCED), CPACR=0x00000000 (CP10/CP11 disabled), ICSR=0x00000803 (VECTACTIVE=3 HardFault). These establish coprocessor access fault with FPU access disabled; hard-float build and absent startup FPU enable explain the failure.
- Shared STM32G474 startup now enables CP10/CP11 via SCB_CPACR mask 0x00F00000 and executes DSB/ISB before RAM initialization/main. Comments explain register and startup operations. No PWM, ADC, output flag or protection changes.
- Rebuild affected target and review/verify diagnostic image before any approved flash with motor supply disconnected. Fix not assembled or tested here; exact faulting PC not captured. G1 HOLD remains.

---

## Consolidated feedback validation — prior checkpoint (2026-12-09)

- Operator reports all tests passed on preceding main cdfb49b; detailed count/log and target build evidence not supplied. Recorded as operator-reported.
- Added explicit sample synchronization provenance to raw current frames, rejected unsynchronized samples in the calculation cascade, invalidated stale/failed ADC observations and added raw validity/frame-age debugger telemetry. Current observer remains asynchronous and opt-in. Diagnostic freshness window is not a protection setting.
- Expanded host feedback tests to exercise nonzero synthetic speed/current requests, duty bounds, duplicate updates, zero demand, missed deadlines, unsynchronized/stale samples and overcurrent. Corrected late Hall edge timeout ordering in host simulation and prohibited copying reference-owning simulation objects.
- No physical output flag change, no new physical activation, no guessed calibration. New changes not compiled in connector environment. Remaining hardware dependency: synchronized ADC, measured calibration, verified protection/idle behavior and physical commissioning release. Do not equate reported host test pass with G1 closure.

---

## First rotation software orchestration — prior checkpoint (2026-12-09)

- Added host-only FirstRotationSimulation owning its own RAM PWM sink and fake trip input; no injectable physical adapter or target linkage. Uses actual UART parser, SixStepDrive, DB42S03 table and MotorRunExecutor. Central fixture configuration defines synthetic PWM, current and timing limits. Stationary initial Hall, START/STOP/STATUS, six-sector dispatch, duplicate suppression and sticky current/feedback/Hall/command/run timeout faults covered by new regression cases.
- Simulation status explicitly denies physical authorization. Samples and timestamps are synthetic, not calibrated ADC or a hardware scheduler. Physical target and single M55_ENABLE_MOTOR_OUTPUT=0 definition unchanged. Speed PI remains separate. G1 HOLD remains.
- Host regression registered as first_rotation_simulation_tests; not executed in connector environment. Next: run host suite; actual synchronized ADC, protection qualification, and physical execution remain pending. Comments added for learning.

---

## Single output build flag / unloaded scope — prior checkpoint (2026-12-09)

- Operator reports first motor_run_test has no mechanical load attached; scope is initial Hall six-step rotation, not rated-speed or PI tuning.
- Kept M55_ENABLE_MOTOR_OUTPUT=0 as the sole definition in motor_run_test/CMakeLists.txt. Removed duplicate default-on source definitions, added missing/invalid macro build checks, explicit START build-disabled response and STATUS build flag telemetry. Persistent convention in AGENTS.md.
- Existing runtime authorization and G1 HOLD unchanged. Candidate physical adapter retained, no new activation-ready firmware or guessed limits. No load does not prove stall current protection or verified shutdown. Current feedback/protection and timeouts remain unresolved. No build, flash, wiring or power changes performed.

---

## Low-level firmware readability — prior checkpoint (2026-12-09)

- Operator requested brief comments for register addresses and similar low-level code. Added persistent convention to AGENTS.md.
- Named DWT/CoreDebug registers, enable masks and nominal timing constants in motor_run_test/main.cpp; explained CYCCNT reads, unsigned wrap handling, nominal microsecond conversion and Hall timestamp purpose. Added UART and ADC register/bit comments in the newly developed acquisition path. No intentional behavior or configuration change.
- Comment/constant refactor only; build not executed here. Earlier ARM compiler compatibility fix still awaits reported local validation. G1 HOLD remains.

---

## Embedded math header compatibility — prior checkpoint (2026-12-09)

- Operator reported ARM GCC 14.3.1+st.2 target build failure in libstdc++ special-function headers (std::__throw_domain_error unavailable) while compiling velocity_controller.cpp, hall_speed_estimator.cpp and feedback_loop.cpp.
- Replaced their hosted cmath dependency with existing freestanding finite check and new float magnitude helper; no compiler installation changes, gain/limit changes, or physical output authorization. Exact root cause within toolchain headers not independently established.
- Rebuild same target and rerun host suite; fix not yet compiled against operator toolchain. G1 HOLD remains.

---

## Feedback acquisition and cascade — prior checkpoint (2026-12-09)

- Main baseline 369105772a04746e44db89a47cba418345d708d4 after PR3 merge. Added opt-in ADC1 raw observation (PA0/PC1/PC0 ADC1 channels 1/7/6 per DS12288 Rev6 table12 page59), bounded init and polling, raw frame/status readback. RM0440 Rev9 ADC initialization text reviewed, screenshot unavailable. No PWM-synchronized acquisition or calibrated feedback claim. Hardware route/ADC calibration still pending. ADC option OFF by default.
- Added portable three-shunt conversion and scheduled speed/current PI cascade with explicit timestamps, sample validity and limits, sticky faults and acceleration ramp. Target connects nominal DWT-timestamped Hall speed and raw ADC observation to calculation-only preview (zero demand, incomplete configuration); no physical duty dispatch. DWT not qualified scheduler. Target motor output compile definition now 0, not electrical proof of idle safety.
- Added targeted host test for raw conversion/default rejection; no build or target execution verified. Existing UART START authorization unchanged. G1 HOLD; no flash/power/wiring changes. Actual synchronized ADC, validated gains, control scheduler and physical closed-loop execution remain open.

---

## UART command reception — prior checkpoint (2026-12-09)

- bench-control-config baseline 8b8ef5fb4188864c755037c9834094a7b8b4aeb9. Added USART2 RX and bounded ASCII START/STOP/STATUS parser to motor_run_test. Commands processed outside Hall-edge block. START remains rejected by unchanged qualification and operator authorization; STOP requests disable; STATUS queues observation. No automatic retry, no duty/speed control or physical activation added.
- Parser tests registered, not executed here; target build and UART electrical behavior unverified. Existing G1 HOLD unchanged. No flash or hardware changes. Existing current-loop/ADC/timeout integration remains incomplete.
- Updated target README; prior statement no UART receive or START source superseded.

---

## Bench tuning branch — prior checkpoint (2026-12-01)

- Branch bench-control-config based on 555016a2bb6eae37a4dbfc696ef40d7a66687c3b. User reports manually verified power stage, current sense and thermal/fault lines; scope/results not supplied. Existing G1 HOLD not released by report.
- Added portable configurable demand planner, BENCH_TEST_MODE flag, centralized duty/current/ramp/freshness limits, sticky current/thermal/hardware/feedback/clock faults and read-only status. No physical output or motor-run gate bypass. Host test registered; tests not executed in connector environment. Main unchanged.
- Inspected latest main: DB42S03 candidate commutation table and MotorRunGate already present. Existing table retained; its polarity/physical qualification not established by this change. Not a motor rotation image.
- Next dependency remains qualified physical backend and verified protection. No repeat prior checks requested.

---

## DB42S03 drawing incorporation — prior checkpoint (2026-11-30)

**Status:** MOTOR DATASHEET PROFILE UPDATED; M1 REPORTED_RUNTIME_OBSERVATION_PASS / G1 HOLD.
- Operator supplied successful 12-word diagnostic snapshot: counter 20070618, all five TIM1 observations zero, timer mismatch zero, Hall code 1, Hall fault zero, ADC clock/validity and physical authorization zero. One snapshot confirms diagnostic execution, not electrical protection or timing. No repeat readback/build/flash needed. See M1–M3 plan.
- Operator supplied successful OpenOCD programming/verify/reset log for commissioning diagnostics ELF. Target 3.283124 V, IDCODE 0x20036469, 512 KiB flash. Exact ELF hash/source not supplied. No post-reset runtime evidence or supply state established by log. Next read-only diagnostics observation with motor supply disconnected; no additional build/flash required. See M1–M3 plan.
- Operator uploaded Nanotec DB42S03 one-page drawing rev4 (2014-10-24); visual inspection confirms 8 poles, 4 pole pairs, delta winding, 24 Hall impulses/rev, motor ratings, wire labels and manufacturer commutation chart. Documentary motor alignment question resolved in part; installed harness correspondence, shaft-end direction, Hall electrical output type, peak duration and independent protection remain open.
- Portable DB42S03 profile now stores documented ratings and pole count; inventory structural completeness and nominal compatibility tests updated. Existing observed Hall sequence retained, no executable commutation table or activation path introduced. Provenance remains Reported for mixed manufacturer/bench data. See docs/db42s03_datasheet_review.md.
- Tests not executed here. Existing targeted host hardware_profile_tests should be checked when next building; no repeat of prior hardware checks requested. No G1 entry closed, no flash/power/wiring changes. Next substantive dependency: qualified electrical protection and installed correspondence.

---

## M2 manufacturer protection review — prior checkpoint (2026-11-30)

**Status:** DOCUMENTARY REVIEW COMPLETE FOR AVAILABLE SOURCES / G1 HOLD.
- Follow-up operator breakdown checked visually against DS12288 table13 and IHM08M1 schematic sheets1–3. MCU BREAK capability confirmed; reset pull-up assertion not supported, separate CPOUT/BKIN paths distinguished, motor wiring/offset/pole-pair claims unverified. Refined manufacturer questions recorded, not sent.
- Official ST and Nanotec source review recorded in docs/m2_protection_review.md. Existing comparator protection, timer BREAK capability, gate-driver polarity/interlock/dead time and motor ratings confirmed on paper. No installed-board validation or independent inhibit proof.
- All eight G1 qualification entries remain open. Nanotec PDF visual retrieval unavailable; motor alignment unresolved. No new runtime firmware or test requested. Manufacturer inquiry drafts prepared, not sent.
- Next: obtain revision-specific manufacturer answers and qualified protection assessment, then validate with appropriate instruments. Supply reported off; keep disconnected. No flash/power/wiring changes.

---

## M1–M3 commissioning — prior checkpoint (2026-11-30)

**Status:** M1 PARTIAL TARGET STATIC_BINARY_REVIEW_PASS; M2 AND M3 BLOCKED. G1 HOLD.
- Operator supplied successful link log for commissioning diagnostics: text 2024 B, data 0, bss 48 B; FLASH 0.39%, static RAM 0.04%. Checklist confirms commit, configuration, build, ELF, empty undefined-symbol output and disassembly generation. Original ELF/map/disassembly subsequently received and reviewed; ZIP CRC passed, ELF SHA256 2440db874e8e2d0de8ae91da21154747ac2c954bd1bce6476cddd28411b2d287. See M1–M3 plan.
- Three nonfatal C compiler warnings from C++-only flags; scoped four C++ flags to CXX in CMake. No runtime source changes. Corrected build not yet verified. Preserve original build evidence before rebuilding.
- Operator confirms original hardware unchanged and prior photos sufficient as working baseline; DMM only, keep supply disconnected. No repeat photos/host simulation requested.
- New isolated target commissioning_diagnostics: real disabled TIM1 init/readback, existing Hall input adapter + portable drive fault observation, ADC12 clock observation only (no ADC conversions). No gate GPIO, PWM enable or actual current feedback. Existing targets unchanged.
- M1 partial build/static review complete; no repeated build or host tests needed for reviewed artifact. CMake warning fix remains untested. Next M2 qualified protection review; actual ADC/PWM integration and M3 remain blocked. No target execution.
- M2 qualification requirements and M3 commissioning acceptance defined in docs/m1_m3_commissioning.md. Independent inhibit, dynamic protection and phase alignment unresolved; no power, flash, wiring or activation. Actual ADC/PWM integration remains pending.
- Acceptance: [x] M1 reported build; [x] independent binary review; [ ] remaining M1 electrical prerequisites and integration; [ ] M2 qualified acceptance; [ ] M3 commissioning. No further speculative simulation phases.

---

## Phases 49–54 — prior checkpoint (2026-11-30)

**Status:** PHASE49 STATIC_BINARY_REVIEW_PASS (prior artifact); PHASE54 REPORTED_HOST_AND_ARM_BUILD_PASS. G1 HOLD.
- 2026-11-30: user reports matching source_commit 94f43a66f6729d1c730c4593a3d9114a27ffeeb8, CTest 26/26, Python motion 5/5, ARM builds 2/2. Full scenario hashes and report/final marker not supplied. Latest ARM archive phase23-evidence-fapgohvd.zip subsequently received: CRC pass, matching source commit, independently computed ELF hashes match prior audited artifacts. STATIC_BINARY_REVIEW_PASS.
- Uploaded phase23-evidence-3255psox.zip independently checked: CRC pass, source c20b03d, both actual ELF SHA256 identical to historical reviewed binaries; manifest sizes 660/1412 and undefined NONE. Supplied disassembly confirms non-actuating path. See docs/phase_49_54_pwm_review.md.
- Previous host checklist reported completed; raw host output not provided. Phase50–53 read-only review interface, symbolic stage/observe lifecycle, sticky stop and synthetic Hall-to-PWM integration. Phase54 existing combined verification.
- Local next: preserve existing full host evidence; no repeat build or archive needed for unchanged artifacts. End repetitive simulation phases at 54; next decision is qualified G1 hardware review or separately scoped compatible protected commercial controller evaluation.
- Acceptance: [x] reported CTest and motion pass; [x] reported ARM builds; [ ] full host evidence; [x] independent hash review of latest ARM archive; [x] no hardware changes. No target activation. Next G1 qualified review, not additional speculative phase numbering.

---

## Phases 43–48 — prior checkpoint (2026-11-30)

**Status:** ARM STATIC_BINARY_REVIEW_PASS; host checklist reported complete, raw logs unavailable. G1 HOLD.
- User reports supply output off, DMM only. Keep supply disconnected. User reported Mac toolchain at 16271e6: STM32 GCC/G++ 14.3.1, CMake 4.5.1, OpenOCD 0.12.0.
- PWM arithmetic, symbolic TIM1 review image, mock execution and sticky inhibit, synthetic snapshot/Hall regression, unchanged ARM target evidence workflow. See docs/phase_43_48_pwm_model.md.
- Local next: git pull --ff-only origin main; set known Cube ARM PATH; python3 scripts/verify_host_prototype.py && python3 scripts/collect_arm_evidence.py. Expected 25 CTest and existing motion/scenario tests; ARM archive requires manual review. No tests run here.
- Phase44 is symbolic, not actual register configuration; Phase47 tests Hall and snapshot separately; Phase48 compiles existing non-actuating targets, not model. No real PWM, DTG encoding, target mapping or flash.
- Acceptance: [ ] host verification; [ ] ARM build evidence and manual review; [x] no hardware changes. G1 and Phase18 HOLD. Next qualified hardware review per docs/g1_review_handoff.md.

---

## Offline release candidate — prior checkpoint (2026-11-30)

Next engineering handoff: [G1 review](docs/g1_review_handoff.md).

**Status:** OFFLINE_CTEST_PASS (24/24 user-reported at 8244f582aa58367a15f92046c82ecf35f4757b3b); full release evidence unconfirmed. G1 HOLD.
- 2026-11-30: user reports all 24 CTest entries passed and supplies matching source_commit. Python motion results, scenario hashes, generated report and HOST_EVIDENCE_PASS not included in this excerpt. Do not mark full evidence complete.
- Phase33–38 CTEST_PASS: user reports 23/23 at ff84eec; full Python/scenario evidence not supplied.
- Phases39–42 offline configuration inspection, static HTML diagnostic report, read-only qualification summary, integrated verification and remaining-program roadmap. See docs/offline_release_candidate.md.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 24 CTest, five motion tests, four repeatable traces, offline_report.html and HOST_EVIDENCE_PASS. No new tests executed here.
- Acceptance: [x] CTest 24/24 reported; [ ] full local evidence (motion tests, scenario results, report and final marker); [x] record reported results; [x] no hardware changes.
- Remaining hardware/production phases explicitly NOT COMPLETE. No further invented phase sequence. After verification, review G1 with qualified engineer and exact hardware evidence; separate authorization for physical work. No flash, power, wiring or motion. Commit <=50 chars.

---

## Phases 33–38 — prior checkpoint (2026-11-30)

**Status:** CTEST_PASS (23/23 reported at ff84eec); full evidence unconfirmed. G1 HOLD.
- Phase31–32 CTEST_PASS: user reports 22/22 at 1be80e6, full Python/scenario evidence not supplied.
- Batched six numbered phases: readiness/protection review, portable motor profiles, board/inverter profiles, nominal compatibility screening, multi-axis planning, qualification register and regression. See docs/phase_33_38_hardware_readiness.md.
- DB42S03 and encoder inventory profiles incomplete; no guessed pole pairs/encoder data. NominalMatchOnly never authorizes operation. Current bench logical capacity one axis is planning only. Four-axis test synthetic. No target build changes or hardware actions.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 23 CTest, Python motion 5/5, four repeatable traces and diagnostic summary. No new tests executed here.
- Acceptance: [ ] combined tests pass; [ ] evidence recorded; [x] no hardware changes. G1 requirements all open in hardware/v0_1/qualification_register.json.
- Next: record local verification; prioritize qualified G1 hardware design/review, exact board documentation and instrument access, before additional actuation-related work. No flash, wiring, power or motor commissioning. Commit <=50 chars.

---

## Phases 31–32 — prior checkpoint (2026-11-30)

**Status:** CTEST_PASS (22/22 reported at 1be80e6); full evidence unconfirmed. G1 HOLD.
- User reports 21/21 CTest PASS at ef494ef, including Phase28 managed session and Phase29–30 offline PC tests. Python, scenario hashes and final HOST_EVIDENCE_PASS not included in excerpt; full evidence unconfirmed.
- Phase31 A–D whole-system configuration validation and owned initialization; Phase32 A–D offline V2 datagram adapter, integrated four-motor regression and qualification backlog. See docs/phase_31_32_configuration.md.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 22 CTest, five standalone motion tests, four repeatable traces and diagnostic summary. No new tests executed here.
- Acceptance: [ ] combined tests pass; [ ] evidence recorded; [x] no hardware changes.
- Next: readiness review and prioritized G1 hardware prerequisites, formal interface/qualification requirements; no flash, power or motor activation. Commit <=50 chars.

---

## Phases 29–30 — prior checkpoint (2026-11-30)

**Status:** CTEST_PASS (21/21 reported at ef494ef); full evidence unconfirmed. G1 HOLD.
- User requested two complete numbered phases before testing; Phase28 remains implemented/unverified. No invented pass.
- Phase29 A–D offline architecture, read-only diagnostic view, machine-readable protocol and Python codec, C++/Python interop.
- Phase30 A–D evidence integrity inspection, automated summary, negative tests and documentation. See docs/phase_29_30_offline_pc.md.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 21 CTest, five standalone motion tests, four repeatable traces and diagnostic summary. No new tests executed here. Python3 now required for host test configure.
- Acceptance: [ ] combined tests pass; [ ] evidence recorded; [x] no hardware changes.
- Next: Phase31 design review of target-independent adapters, configuration and qualification backlog, prioritize G1 prerequisites. No live communication, flash or motor power. Commit <=50 chars.

---

## Phase 28A–D — prior checkpoint (2026-11-30)

**Status:** CTEST_PASS in combined ef494ef run; full evidence unconfirmed. G1 HOLD.
- Phase 27 CTEST_PASS: user reports 18/18 at d39fd1b, schema 2; no Python result, scenario hashes or HOST_EVIDENCE_PASS supplied this turn. Full evidence unconfirmed.
- Phase 28A–D review, managed session owning queue/client/server, cancellation and explicit simulated group stop, stable V2 diagnostic mappings and regression tests. See docs/phase_28_managed_session.md. Legacy APIs retained; no network or hardware.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 19 CTest entries, Python 5/5, four repeatable traces. No new tests executed here.
- Acceptance: [ ] fresh host verification; [ ] evidence recorded; [x] no hardware changes.
- Next prompt: Phase 29A–D architecture consolidation, read-only PC diagnostic views, machine-readable protocol specification and cross-language codec, integrated host regression. G1/Phase 18 HOLD. Commit <=50 chars.

---

## Phase 27A–D — prior checkpoint (2026-11-30)

**Status:** CTEST_PASS (18/18 reported at d39fd1b); full evidence unconfirmed. G1 HOLD.
- Phase 26 HOST_VERIFIED: user log at b6d44c6, 17/17 CTest PASS (1.87 s), Python 5/5, HOST_EVIDENCE_PASS, all four scenario hashes unchanged. Partial terminal log; compiler details not supplied this turn.
- Phase 27A–D: V2 session-aware codec and loopback, fixed client binding, explicit response deadline and sticky client lock, extended diagnostic reply and regression tests. V1 preserved. See docs/phase_27_session_transport.md.
- Client timeout does not cancel queued frames or guarantee remote stop. No authenticated session negotiation, actual transport or autonomous watchdog. No target code changes.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 18 CTest entries, Python 5/5, four repeatable traces. No new tests executed here.
- Acceptance: [ ] fresh host verification; [ ] evidence recorded; [x] no hardware changes.
- Next prompt: Phase 28A–D transport lifecycle review, queue cancellation/stop semantics, diagnostic code stabilization and host fault scenarios. Phase 18/G1 HOLD. Commit <=50 chars.

---

## Phase 26A–D — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at b6d44c6). G1 HOLD.
- Phase 25 HOST_VERIFIED: user clean AppleClang 17 build at 04fe7d0, 16/16 CTest PASS (1.72 s), Python 5/5, HOST_EVIDENCE_PASS. All four scenario hashes match Phase 24. Raw traces not supplied.
- Phase 26A–D implemented independent Python struct/zlib golden command/reply vectors, bounded eight-frame host FIFO, diagnostic client single outstanding request and correlated reply checks, integrated delayed delivery/negative tests. See docs/phase_26_queued_transport.md.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 17 CTest entries, Python 5/5, four repeatable traces. No new tests executed here.
- Acceptance: [x] fresh host verification; [x] evidence recorded; [x] no hardware changes.
- Next prompt: Phase 27A–D explicit client timeout lifecycle, session correlation design, richer diagnostic outcomes and fault-injection regression. No real network or target activation. Phase 18/G1 HOLD. Commit <=50 chars.

---

## Phase 25A–D — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at 04fe7d0). G1 HOLD.
- Phase 24 HOST_VERIFIED: user log at e5cbe7c, fresh AppleClang 17 build, 15/15 CTest (1.57 s), Python 5/5, four traces repeated byte-identically, schema 2 manifest and HOST_EVIDENCE_PASS. Reported hashes: nominal 9db97e34e10c61560de08fec17ac64a29b58c8fcee2d6d595a947b3a40ab12a2; obstacle 91437cd73578380f1c388692f87eb794a6afd7cf83fcd53f943aa0db3fff4ae9; replay 69095ac086209592467bfe45cb3798ef5145c8b2baa551ec690438f4e571cef3; timeout f55174822b2bc1a38f748e1b3c1000acf736e702f9b9c3102c4b98f081c3e501. Raw traces not supplied.
- Phase 25A–D host-only fixed wire contract, command/reply codec, simulated loopback and regression test. See docs/phase_25_wire_protocol.md. Explicit local authorization and synthetic snapshot required; CRC not security authentication. No actual transport or hardware.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Expected 16 CTest entries, Python 5/5, four repeatable traces. No new tests executed here.
- Acceptance: [x] fresh host verification; [x] evidence recorded; [x] no hardware changes.
- Next prompt: Phase 26A–D protocol conformance vectors and negative tests, bounded simulated transport queue, host PC diagnostic client contract and integrated regression. Review current source before implementing. G1 and Phase 18 HOLD. Commit <=50 chars.

---

## Phase 24A–D — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at e5cbe7c); G1 HOLD.
- Phase 23C STATIC_BINARY_REVIEW_PASS: uploaded ZIP inspected, independent ELF hashes equal manifest and earlier Phase15B.2 hashes; 660/1412 B, no named undefined symbols, both vectors and disassembly reviewed. See docs/phase_23c_binary_audit.md. Phase 23A–D complete within static/document scope; no physical release.
- Batched Phase 24A–D: host evidence packaging script, trace v2 metadata and pre/post status/inhibit fields, repeatable scenario validation and prioritized backlog. See docs/phase_24_host_evidence.md.
- Local next: git pull --ff-only origin main && git rev-parse --short HEAD && python3 scripts/verify_host_prototype.py. Fresh build, 15 CTest, Python 5/5, four traces twice, manifest. Script and modified diagnostics not executed here.
- Acceptance: [x] fresh host tests pass; [x] deterministic traces validated; [x] evidence recorded; [x] no hardware changes.
- Next prompt after pass: Phase 25A–D host-only versioned command/telemetry wire contract, strict decoder, loopback transport and negative regression tests. No real network/target activation. G1 and Phase 18 HOLD. Commit <=50 chars.

---

## Phase 23A–D — prior checkpoint (2026-11-30)

**Status:** STATIC_BINARY_REVIEW_PASS / DOCUMENTED; G1 HOLD.
- Phase 22A–D HOST_VERIFIED: clean build at f96be98, AppleClang 17.0.0.17000013, 15/15 CTest PASS (1.68 s), Python 5/5 PASS; all four CSV scenarios reviewed. Nominal four confirmed simulated commands, timeout tick 10, obstacle/replay tick 1, each four successful mock disable results and subsequent Stopped. User evidence, no assistant execution.
- Phase 23 readiness and release gates, traceability and ARM evidence procedure documented. Current target entrypoints reviewed; prior binary audit applies to f316045 only. No target or host firmware changes.
- Added scripts/collect_arm_evidence.py for fresh build-only collection of both targets, source/toolchain identity, ELF hashes, size, undefined symbols, maps/disassembly/symbols/sections/vectors. Script not run here. Use STM32Cube 14.3.1 candidate previously successful, no hardware.
- Changed files: docs/phase_23_readiness.md, docs/phase_23_traceability.md, docs/phase_23_arm_evidence.md, scripts/collect_arm_evidence.py, PROJECT_CONTEXT.md.
- Local next: git pull --ff-only origin main; select STM32Cube PATH; python3 scripts/collect_arm_evidence.py; upload evidence archive. Manual binary review required. No need to rerun unchanged host tests for this documentation/tooling commit.
- Acceptance: [x] Phase 22 host evidence recorded; [x] readiness/traceability documented; [x] script and both ARM builds successful; [x] current binary audit; [x] physical release HOLD.
- Next prompt after evidence: complete Phase 23C static review and record; Phase 24A–D host packaging, diagnostic trace hardening, reproducible scenario evidence and backlog prioritization, or separately authorized qualified hardware review. No flash/power/wiring. Commit <=50 chars.

---

## Phase 22A–D — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user clean-build log at f96be98). G1 HOLD.
- Phase 21A–D HOST_VERIFIED: user log at 3f4fc7a, scheduler and supervisor compiled, 10/10 CTest PASS (0.35 s), Python 5/5 PASS. Incremental build.
- Batched four steps: host verification review, bounded diagnostic event trace, deterministic executable scenario runner, regression/clean-build procedure. See docs/phase_22_host_verification.md.
- EventLog fixed 128 entries, drop newest/count losses; numeric CSV, optional fields blank, stop outcomes in registration order. ObservedSystem logs delivered events and first stopped transition; no actual hardware or real-time assurance.
- Four runner scenarios nominal, timeout, obstacle, replay; new diagnostics test plus four scenario registrations, total 15 CTest entries. No dependencies or target code added.
- Changed files: CMakeLists.txt, simulation/include/system_diagnostics.hpp, simulation/src/system_diagnostics.cpp, simulation/src/system_scenario_runner.cpp, tests/test_system_diagnostics.cpp, docs/phase_22_host_verification.md, PROJECT_CONTEXT.md.
- Local tests pending: follow fresh build commands in docs/phase_22_host_verification.md; use new directory if existing. Expected 15/15 CTest, Python 5/5, scenario CSV. No assistant execution.
- Acceptance: [x] fresh host configure/build; [x] 15 CTest pass; [x] Python 5/5; [x] scenario CSV reviewed; [x] evidence recorded; [x] no hardware changes.
- Next prompt after pass: Phase 23A–D prototype release readiness review, requirements-to-test traceability, non-actuating ARM rebuild/static review plan and release evidence/hardware prerequisites. Batch compatible steps; target binaries need separate local evidence. G1 HOLD and Phase 18 HOLD. Commit <=50 chars.

---

## Phase 21A–D — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at 3f4fc7a). G1 HOLD.
- Phase 20A–C HOST_VERIFIED: user log at 0313acd, new sensor/supervisor tests compiled, 9/9 CTest PASS (0.32 s), Python 5/5 PASS. Incremental build.
- Batched four steps per user request: architecture review, command binding/replay validation, deterministic scheduler and integrated tests. See docs/phase_21_system_scheduler.md.
- Fixed per-motor full address/source/epoch/age policy, monotonic sequence and issued timestamp. Caller-driven poll checks all running motors before routing; sensor ingest cannot conceal silent command expiry. Conservative all-stop after possible execution on invalid envelope or sensor failure, sticky rollback stop; supervisor arms on any apply attempt. No authentication, asynchronous watchdog, hardware safety claim or real driver.
- New host-only system_scheduler_tests; total ten CTest suites. Changed files: simulation/include/system_scheduler.hpp, simulation/src/system_scheduler.cpp, simulation/include/peripheral_supervisor.hpp, simulation/src/peripheral_supervisor.cpp, tests/test_system_scheduler.cpp, CMakeLists.txt, docs/phase_21_system_scheduler.md, PROJECT_CONTEXT.md.
- Local tests pending: git pull --ff-only origin main && git rev-parse --short HEAD && cmake --preset host-debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure && python3 -m unittest discover -s tests -p test_motion_model.py.
- Acceptance: [x] 10 CTest suites pass; [x] Python 5/5 pass; [x] local evidence recorded; [x] no hardware changes.
- Next prompt after pass: Phase 22A–D host verification consolidation, diagnostic/event reporting, deterministic scenario runner and regression/clean-build evidence. Batch compatible steps, review actual source first. Phase 18 physical commissioning HOLD, G1 HOLD, no flash. Commit <=50 chars.

---

## Phase 20A–C — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at 0313acd). G1 HOLD.
- Phase 19B HOST_VERIFIED: user log at 28df91e, new manager and tests compiled; 7/7 CTest PASS (0.19 s), Python 5/5 PASS. Incremental build.
- Batched three steps per user request. Design docs/phase_20_peripheral_integration.md; normalized sensor contracts and supervisor implemented in simulation only. Camera/LiDAR derived clearance in metres, legacy boolean, explicit source/frame/unit/sequence/ticks and freshness; all required inputs. No actual device protocol or production threshold. Supervisor owns registry and manager; permits only valid sensors plus existing explicit command authorization; after confirmed simulated execution, rejected input or invalid poll trips all registered motors. No automatic rearm or real scheduler.
- Changed files: simulation/include/sensor_registry.hpp, simulation/src/sensor_registry.cpp, simulation/include/peripheral_supervisor.hpp, simulation/src/peripheral_supervisor.cpp, tests/test_sensor_registry.cpp, tests/test_peripheral_supervisor.cpp, CMakeLists.txt, docs/phase_20_peripheral_integration.md, PROJECT_CONTEXT.md.
- Tests not executed here. One consolidated local check from root: git pull --ff-only origin main; git rev-parse --short HEAD; cmake --preset host-debug; cmake --build build --parallel; ctest --test-dir build --output-on-failure; python3 -m unittest discover -s tests -p test_motion_model.py.
- Acceptance: [x] 9 CTest suites pass; [x] Python 5/5 pass; [x] local evidence recorded; [x] no hardware changes.
- Next prompt after pass: Phase 21A system integration review, 21B command identity/replay and deterministic scheduler design/host implementation, 21C system regression as justified. Batch compatible software steps before local verification. Do not equate simulation with physical safety. Phase 18 remains HOLD. Commit <=50 chars.

---

## Phase 19B — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at 28df91e). Phase 18 and G1 HOLD.
- Phase 17B HOST_VERIFIED: user log at 1cea0d7, changed mock coordinator and tests compiled; 6/6 CTest PASS (0.15 s), Python 5/5 PASS. Incremental build.
- Phase 19A design recorded in docs/phase_19a_multi_motor_design.md. Phase 19B fixed-capacity simulation-only registry owns independent mock coordinators, explicit motor/controller/channel identity, duplicate resource checks, registration sealing, timed routing, explicit Independent or Group stop policy, all-stop report and sticky manager stop. Eight slots chosen as prototype capacity; tests exercise four motors across two logical controllers. No physical hardware mapping.
- Group policy reacts to coordinator inhibit, not every ordinary disable; partial initialization failure stops all. Unknown/mismatched address rejected without dispatch. No automatic rearm, real scheduler, replay authentication, actual hardware resource allocation or simultaneous stop guarantee.
- Changed files: simulation/include/multi_motor_manager.hpp, simulation/src/multi_motor_manager.cpp, tests/test_multi_motor_manager.cpp, CMakeLists.txt, docs/phase_19a_multi_motor_design.md, PROJECT_CONTEXT.md. Seventh CTest under BUILD_TESTING only. No production or target changes.
- Local tests pending: git pull --ff-only origin main; git rev-parse --short HEAD; cmake --preset host-debug; cmake --build build --parallel; ctest --test-dir build --output-on-failure; python3 -m unittest discover -s tests -p test_motion_model.py.
- Acceptance: [x] seven CTest suites pass; [x] Python 5/5 pass; [x] evidence recorded; [x] no hardware changes.
- Next prompt after pass: Phase 20A peripheral and legacy integration architecture; review existing platform interfaces and define host-only typed sensor/command contracts, freshness, source identity, frame/unit metadata and explicit supervisory boundaries. Phase 20B implementation and tests. No real device drivers or hardware enable. Continue until local verification. Commit <=50 chars. G1 HOLD.

---

## Phase 17B — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at 1cea0d7). G1 HOLD.
- Phase 16B.2 HOST_VERIFIED: user log at 46fabf6 shows new mock coordinator and tests compiled, six CTest suites PASS (0.18 s), Python 5/5 PASS. Incremental build.
- Phase 17A review completed in docs/phase_17a_fault_inhibit_design.md. Phase 17B simulation-only sticky coordinator inhibit, timed command validation, explicit serialized trip, separate post-apply fault/mismatch injection and regression tests implemented.
- First cause retained, generic C fault latch separate; no implicit recovery. Untimed cycle retained for tests, not a watchdog. Tick units and max age supplied by test caller, no actual timing or hardware guarantees. No production firmware or target modifications.
- Changed files: simulation/include/mock_motor_coordinator.hpp, simulation/src/mock_motor_coordinator.cpp, tests/test_mock_motor_coordinator.cpp, docs/phase_17a_fault_inhibit_design.md, PROJECT_CONTEXT.md.
- Tests not run here. Local verification: git pull --ff-only origin main; git rev-parse --short HEAD; cmake --preset host-debug; cmake --build build --parallel; ctest --test-dir build --output-on-failure; python3 -m unittest discover -s tests -p test_motion_model.py.
- Acceptance: [x] six CTest suites pass; [x] Python 5/5 pass; [x] evidence recorded; [x] no hardware changes.
- Next prompt after pass: Phase 19A simulation-only multi-motor registry architecture; Phase 18 commissioning remains HOLD. Review identity uniqueness, resource ownership, independent vs group stop policy, fault propagation, command routing and four-motor tests. No physical enable, flash or wiring. Continue automatically until local verification. Commit <=50 chars.

---

## Phase 16B.2 — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at 46fabf6). G1 HOLD.
- Phase 16B.1 HOST_VERIFIED: user terminal log at bd8b156, adapter and tests newly compiled, five CTest suites PASS (0.18 s total), Python 5/5 PASS (0.003 s). Incremental local build, not assistant execution.
- Phase 16B.2 owns a generic backend context and private mock operations in a noncopyable/nonmovable simulation-only coordinator. Explicit motor/controller IDs, serialized snapshot and authorization. No external operations injection or real backend pointer. Diagnostic copy strips callable pointers.
- Cycle produces adapter decision, optional pre-status/apply/disable/post-status results, and explicit simulated execution confirmation. Requires valid pre-status without latch, successful apply and valid ACTIVE post-status. All other paths attempt disable; original failures retained separately. No automatic reinit/rearm. Software fault/authorization rejection is disable intent; backend-reported fault/inhibit remains sticky. Disable success does not confirm physical or simulated status until queried.
- Test coverage: normal dispatch, independent IDs, zero duty, authorization withdrawal, drive fault, apply/status failures, dual apply/disable failures, failed init, invalid identity, no retry after inhibit. Mock fault injection is limited to per-operation result codes; post-apply-only status failure and asynchronous events deferred to Phase 17 review.
- Changed files: simulation/include/mock_motor_coordinator.hpp, simulation/src/mock_motor_coordinator.cpp, tests/test_mock_motor_coordinator.cpp, CMakeLists.txt, PROJECT_CONTEXT.md. New sixth CTest registered only under BUILD_TESTING; no target changes or real hardware dispatch.
- Local tests pending: git pull --ff-only origin main; git rev-parse --short HEAD; cmake --preset host-debug; cmake --build build --parallel; ctest --test-dir build --output-on-failure; python3 -m unittest discover -s tests -p test_motion_model.py.
- Acceptance: [x] build and six CTest suites pass; [x] Python 5/5 pass; [x] evidence recorded; [x] no hardware changes; [x] context updated.
- Next prompt after pass: Phase 17A fault/inhibit architecture review. Inspect actual C++ fault state, C backend and mock coordinator; document fault propagation, asynchronous freshness/timeout needs, independent inhibit requirements and explicit recovery ownership. Then host-only Phase 17B regression/hardening as justified. Do not select hardware settings, flash or energize. Continue automatically until local verification. Commit <=50 chars. G1 HOLD.

---

## Phase 16B.1 — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at bd8b156). G1 HOLD.
- Phase 16B.0 HOST_VERIFIED: user terminal log at HEAD 854e8c4 shows changed C++ files rebuilt, all four CTest targets PASS (0.46 s total), Python 5/5 PASS. Not a clean build or assistant-executed test.
- Added pure host-only application execution request adapter. Serialized drive command snapshot, explicit motor ID and simulation authorization; valid Active/no-fault snapshot maps to validated C request. All other outcomes are explicit Disable intent with reason and canonical invalid request. No callbacks or backend dispatch. No actual motor mapping.
- Decisions: reject nonfinite/out-of-range duty; round represented float to nearest permille using double, halfway upward. Zero numeric duty stays Execute for valid pattern; all-off is separate Disable. Fault/invalid state/nonactive/unauthorized/malformed inputs fail closed. Snapshot is not measured or time-qualified; caller serializes access.
- New host library and CTest target under BUILD_TESTING only. Tests cover six role permutations, duplicate roles, conflicting inputs, all-off, invalid state/ID, authorization, faults, finite duty and rounding, synthetic drive snapshot and independent contexts. Existing STM32 skeleton and target builds unchanged.
- Changed files: CMakeLists.txt, firmware/application/include/application/execution_request_adapter.hpp, firmware/application/src/execution_request_adapter.cpp, tests/test_execution_request_adapter.cpp, PROJECT_CONTEXT.md.
- Tests not run in GitHub editing session. Local commands: git pull --ff-only origin main; git rev-parse --short HEAD; cmake --preset host-debug; cmake --build build --parallel; ctest --test-dir build --output-on-failure; python3 -m unittest discover -s tests -p test_motion_model.py.
- Acceptance: [x] build and FIVE CTest targets pass; [x] Python 5/5 pass; [x] evidence recorded; [x] no hardware changes; [x] context updated.
- Next prompt after pass: Phase 16B.2 mock-only coordinator design/implementation, using explicit per-instance ownership and serialized command snapshots, preserve disable results separately from request failure, sticky software inhibit and hardware fault, no real backend dispatch or target linkage. Review mock lifecycle/authorization/fault behavior first. No hardware configuration, flash, or physical mapping. Continue until local verification. Commit <=50 chars. G1 HOLD.

---

## Phase 16B.0 — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user log at 854e8c4). G1 HOLD.
- Phase 15B.2 static binary review and Phase 16A design completed in 5a2ee74. See docs/phase_15b2_binary_audit.md and docs/phase_16a_integration_design.md.
- Tightened C++ commutation table validation to exactly one source/sink/float per entry; invalid direction lookup returns all-off. Existing logical pattern semantics only, no physical mapping.
- SixStepDrive now stops before configuration, PWM update, start and clear-fault attempts; failed authorization returns Disabled unless fault latched; start requires valid PWM. Invalid direction stops and preserves previous valid direction. A later explicit start may use that previous direction. Fault latch is preserved by stop. This is portable software behavior only.
- Updated existing synthetic test fixture to supply PWM before start; added malformed pattern, invalid direction, failed restart, reconfiguration and independent-drive checks. No target CMake or MMIO changes; existing target binary audit remains specific to earlier ELF hashes, not rebuilt code.
- Changed files: firmware/application/src/six_step_drive.cpp, firmware/motor_control/src/six_step_commutation.cpp, tests/test_six_step_drive.cpp, PROJECT_CONTEXT.md.
- Local tests pending, no assistant execution. Run git pull --ff-only origin main; git rev-parse --short HEAD; cmake --preset host-debug; cmake --build build --parallel; ctest --test-dir build --output-on-failure; python3 -m unittest discover -s tests -p test_motion_model.py.
- Acceptance: [x] build and 4 CTest targets pass; [x] Python 5/5 pass; [x] local evidence recorded; [x] no hardware changes; [x] checkpoint updated.
- Next prompt after pass: Phase 16B.1 pure host request adapter as specified in docs/phase_16a_integration_design.md, with regression tests, no backend dispatch or target linkage. Then Phase 16B.2 mock-only coordinator. Continue automatically until local verification. Preserve G1 HOLD.

---

## Phase 16A — prior checkpoint (2026-11-30)

**Status:** DESIGN_COMPLETE; Phase 16B.0 NEXT; G1 HOLD.
Phase 15B.2 STATIC_BINARY_REVIEW_PASS (uploaded maps/disassembly reviewed). See [binary audit](docs/phase_15b2_binary_audit.md) and [integration design](docs/phase_16a_integration_design.md).
- Both builds at reported f316045 with STM32Cube GCC 14.3.1; five zero TIM1 stores verified in both disassemblies, no extra peripheral writes identified. No physical safety claim; original ELF hashes not independently recomputed.
- Existing C++ path retained; incomplete C commutation drafts excluded. Identified table validation, PWM prerequisite, direction and lifecycle gaps. No physical phase alignment assumed.
- Next prompt: implement Phase 16B.0 portable model hardening as specified in design; host tests, no hardware changes. Then Phase 16B.1 pure request adapter and 16B.2 mock-only coordinator. Record results and next prompt. Commit <=50 chars.
- Files changed: two design/audit documents and PROJECT_CONTEXT.md. No new tests executed, no flash. User requests automatic continuation until local verification or hardware decision.

---

## Phase 15B.2 — prior checkpoint (2026-11-30)

**Status:** STATIC_BINARY_REVIEW_PASS (uploaded textual evidence). Phase 15B.1 HOST_VERIFIED. Physical Phase 15B and G1 remain HOLD.

- Phase 15B.1 evidence: user-provided terminal output confirms local HEAD f3e1d19, successful configure/build, all four CTest targets PASS (total 0.01 s), Python motion-model tests 5/5 PASS. Incremental build, not a clean build or assistant-executed test.
- Phase 15B.2 is build-only binary verification of the existing inverter_protection and six_step_control targets; no source changes, no debugger, no connected board needed. Preserve installed M9 image.
- Attempt at local HEAD d569fef: Homebrew ARM GCC/G++ 16.2.0 selected; inverter_protection configured, compiled and linked successfully; six_step_control failed compiling standard C++ headers <cstdint> and <array>. ELF hashes, size, map/disassembly review not yet received. No source defect established. Do not change motor-control code to compensate for missing toolchain headers.
- Recovery attempt 2 (user terminal evidence): search found STM32Cube GNU tools 14.3.1+st.2 under `$HOME/Library/Application Support/stm32cube/bundles/gnu-tools-for-stm32/14.3.1+st.2/bin` and Homebrew GCC 16.2.0; official Arm 15.2.Rel1 not found by search. Placeholder `/actual/toolchain/bin` did not select a compiler; header probe and repeated six-step build failed with Homebrew, protection built again. Try existing STM32Cube toolchain as a candidate (not yet verified or approved as new baseline): prepend exact quoted bin path, rehash, verify both compiler paths/versions and run C++ header probe. If it passes, build both targets using new `build/phase15b2-cube-protection` and `build/phase15b2-cube-six-step` directories, collect ELF evidence and identify toolchain deviation explicitly. If it fails, restore complete Arm 15.2.Rel1 baseline. No firmware changes or hardware activity.
- Recovery attempt 3: user confirmed both compiler paths resolve to STM32Cube bundle `14.3.1+st.2/bin`; both report GNU Tools for STM32 14.3.rel1.20251027-0700, GCC 14.3.1 20250623. C++17 syntax-only probe including <cstdint> and <array> passed. Candidate toolchain header blocker resolved; actual target compilation/link and binary inspection remain pending. Use fresh cube-protection and cube-six-step build directories. Original Arm 15.2.Rel1 baseline is unchanged pending review.
- Local verification at HEAD f316045 (user terminal output): STM32Cube GNU 14.3.1 built and linked both targets in fresh cube-protection and cube-six-step directories. Protection ELF text/data/bss 660/0/0 B, SHA-256 701f0dade04e4803a58f22e1f61ca99e1baa93086227ec6609813958daebcae0. Six-step ELF text/data/bss 1412/0/0 B, SHA-256 7fd401ddcd4b5cf9292a5e62e8b423cebd75ed23743b96ba464dae3644545067. nm -u emitted no symbols for either. Disassembly files generated but not supplied; map and disassembly review PENDING. Static RAM figures exclude runtime stack. Candidate STM32Cube toolchain works for these builds; original baseline not formally replaced. No hardware activity or firmware source changes.
- Original baseline commands below use complete Arm GNU Toolchain 15.2.Rel1 on PATH. Use new build directories and stop on any command failure:
  ```sh
  git pull --ff-only origin main
  git rev-parse HEAD
  arm-none-eabi-gcc --version
  arm-none-eabi-g++ --version
  cmake -S firmware/target/stm32g474re/inverter_protection -B build/phase15b2-inverter-protection
  cmake --build build/phase15b2-inverter-protection --parallel
  cmake -S firmware/target/stm32g474re/six_step_control -B build/phase15b2-six-step
  cmake --build build/phase15b2-six-step --parallel
  for elf in build/phase15b2-inverter-protection/stm32g474re_inverter_protection.elf build/phase15b2-six-step/stm32g474re_six_step_control.elf; do
    shasum -a 256 "$elf"
    arm-none-eabi-size "$elf"
    arm-none-eabi-nm -u "$elf"
    arm-none-eabi-objdump -d "$elf" > "${elf%.elf}.disassembly.txt"
  done
  ```
- Return terminal log and both .map and .disassembly.txt files from the build directories. No generated binaries need committing. Review startup, linked objects, register writes and all reachable paths against Phase 15A before marking complete.
- Acceptance: [x] both ARM builds successful; [x] source HEAD and toolchain versions recorded; [x] ELF hashes and size recorded; [x] undefined symbols checked (user log); [x] maps and disassembly reviewed; [x] no output-enable or PWM setup found in reviewed paths; [x] results documented. Binary review cannot establish electrical safety. No flash or hardware activity authorized.
- Next: if evidence passes, proceed with non-actuating C/C++ integration design (Phase 16A) while physical Phase 15B remains HOLD. If target builds fail, correct build-only defects first. Independent gate inhibit, installed-board routing, fault response and physical reset behavior remain unverified.

---

## Phase 15B.1 — prior checkpoint (2026-11-30)

**Status:** HOST_VERIFIED (user-provided local logs for f3e1d19). Physical Phase 15B and G1 remain HOLD.
Source baseline: e680384993aa4600d3dfa32502e180590aae60d2. Phase 14C host verification is historical, not verification of these changes.

- Implemented existing contract extensions: status_valid and dispatch_inhibited; invalidation before dispatch; sticky inhibit on dispatched failure or unknown/malformed status; hardware fault precedence; bound disable allowed after failed initialization. No reset/rearm API. Existing STM32 skeleton and all hardware targets unchanged.
- Decisions: blocked apply/init returns HARDWARE_FAULT for latched hardware fault, otherwise EXECUTION_FAILURE even if uninitialized. Successful diagnostic status after software lockout updates historical state but status_valid remains false. Missing callback on an already bound context is treated conservatively as a failure and latches inhibit. A rejected caller request does not itself latch inhibit. A successful disable does not clear latches or confirm physical off.
- Changed files: firmware/motor_control/motor_backend.{h,c}, tests/test_motor_backend.c, PROJECT_CONTEXT.md.
- Tests expanded for invalidation, failed init, failed apply/disable/status, unknown and malformed status/result, fault latching, independent contexts and unsupported STM32. Existing CTest registration unchanged.
- Tests NOT RUN in this GitHub editing session. Local verification required before progressing:
  ```sh
  git pull --ff-only origin main
  git rev-parse --short HEAD
  cmake --preset host-debug
  cmake --build build --parallel
  ctest --test-dir build --output-on-failure
  python3 -m unittest discover -s tests -p test_motion_model.py
  ```
- Acceptance: [x] host build and 4 CTest targets pass; [x] Python 5 tests pass; [x] results recorded; [x] no hardware target changes; [x] checkpoint updated. No flashing or bench activity.
- Next prompt after passing local tests: Phase 15B.2 build-only target evidence. Follow the existing target READMEs and Phase 15B.0 design; build inverter_protection and six_step_control separately, collect compiler version, ELF hash, map, size, undefined symbols and disassembly, review against Phase 15A. No flashing. Record results and blockers in PROJECT_CONTEXT.md. If host tests fail, fix only failures first.
- Workflow: continue directly through authorized software tasks until local verification or hardware decision is needed. Commit subject <=50 characters. Do not equate software inhibit with independent hardware protection.

---

## Phase 15B.0 — prior checkpoint (2026-11-30)

**Status:** DESIGN_COMPLETE; Phase 15B.1 NEXT; physical Phase 15B HOLD; G1 HOLD.
Source baseline: 860eaf31d9811f2b76b9702a6ccf5341ffb5853e. Phase 14C HOST_VERIFIED remains historical.

- Design: [docs/phase_15b0_safe_output_contract.md](docs/phase_15b0_safe_output_contract.md).
- Existing STM32 skeleton already fails closed; no duplicate safe-output API needed.
- Identified gaps: stale confirmed state not separately invalidated, failed init prevents best-effort disable, dispatched failures do not consistently inhibit subsequent requests.
- Design decision: reuse generic backend, add per-context observation validity and sticky software dispatch inhibit in next phase; no recovery API or physical authorization. Bound disable remains callable after failure.
- Changed files: design document and PROJECT_CONTEXT.md only. No firmware changes, tests or target build run. No hardware activity.
- [x] Existing backend reviewed; [x] mock-test plan recorded; [x] no unsupported physical state claimed; [x] electrical prerequisites and ownership documented; [x] no register/hardware changes; [x] checkpoint updated.

### Next prompt — Phase 15B.1

Read AGENTS.md, this checkpoint and docs/phase_15b0_safe_output_contract.md. Implement the minimal host-only contract extensions in the existing generic backend header/source and tests, according to the design and acceptance cases. Preserve STM32 unsupported callbacks, no hardware operations or target linkage. Run all host checks or record pending local execution. Update PROJECT_CONTEXT.md with changes, actual results, blockers, next prompt and checklist. Commit subject <=50 characters. G1 HOLD.

Acceptance: [ ] status validity distinct from historical state; [ ] dispatched failures latch software inhibit; [ ] bound disable callable after failed init; [ ] no implicit recovery; [ ] per-motor independence; [ ] STM32 remains non-actuating; [ ] host tests pass; [ ] context updated.

### Subsequent Phase 15B.2 — build-only evidence

Build existing disable-only ARM targets in separate directories, capture toolchain version, commit, ELF hashes, maps, sizes, undefined symbols and disassembly. Review against Phase 15A; record differences and missing evidence. No flashing or hardware actions. Physical Phase 15B remains HOLD until qualified electrical review.

---

## Phase 15A — prior checkpoint (2026-11-30)

**Status:** SOURCE_AUDIT_COMPLETE; hardware verification UNKNOWN; G1 HOLD. Supersedes older next-action statements. Phase 14C HOST_VERIFIED remains unchanged.

- Source baseline: e17c262833b2697e1f742e12bb515894ddee824f.
- Audit: [docs/phase_15a_tim1_safety_audit.md](docs/phase_15a_tim1_safety_audit.md).
- Existing inverter_protection and six_step_control targets already reset TIM1 and clear BDTR, CCER, CR1, AF1, AF2. No gate GPIO/AF, PWM timing, comparator or BREAK configuration. CR2/CCMR/CCR/ARR/CNT and other untouched registers are reset-dependent, not verified settings. Startup does not force gate state before main; default exception handler loops without shutdown.
- Phase 14C STM32 backend is host-only and returns UNSUPPORTED; not wired into actual hardware targets. No source evidence supports earlier claims of enabled outputs.
- Blockers: actual board revision/links/bias, driver input and gate behavior across reset/power/fault, independent inhibit, overcurrent trip, verified break routing and dead time; no target ELF or readback obtained in this audit.
- Changed files: docs/phase_15a_tim1_safety_audit.md and PROJECT_CONTEXT.md only. No tests run (documentation-only source review); no flash or hardware action.
- Next: Phase 15B.0 software-only safe-output contract. Physical Phase 15B gate initialization remains HOLD until qualified hardware evidence/review. This narrower intermediate phase is intentional.

### Next prompt — Phase 15B.0

Read AGENTS.md, PROJECT_CONTEXT.md, docs/phase_15a_tim1_safety_audit.md and current backend source. Design a minimal non-actuating safe-output contract with explicit unsupported/unverified states, caller-owned context and mock-testable fail-closed behavior. Identify whether existing backend already satisfies it; avoid redundant APIs. Specify evidence required for future hardware initialization, target build/disassembly verification plan and acceptance tests. No MMIO, pin mux, PWM, BREAK or comparator configuration, no flash or bench activity. Update PROJECT_CONTEXT.md with findings, changed files, actual test results (or not run), blockers and next prompt. Commit subject <=50 characters. G1 HOLD.

Checklist:
- [ ] Existing backend contract reviewed against audit; gaps identified.
- [ ] Software-only design and mock-test plan recorded.
- [ ] No unsupported physical state claimed as confirmed.
- [ ] Electrical prerequisites and ownership documented.
- [ ] No gate/PWM/register changes or hardware actions.
- [ ] PROJECT_CONTEXT.md updated; G1 HOLD preserved.

---

## Phase 14C — prior host verification checkpoint (2026-11-30)

**Status:** Phase 14C HOST_VERIFIED (user-provided local logs); Phase 15A NEXT. G1 HOLD remains unchanged; no flashing, register access, PWM or motor power. This checkpoint supersedes older phase-status statements below, which remain historical.

- Phase 13D REOPENED: prior reported passes did not match repository evidence. The generic header used an undeclared operations type and had no request parameter; generic source and execution-request header were absent. Request source dereferenced NULL, accepted duplicate roles and constructed motor ID zero. Root CMake was C++ only and no reported C tests existed in the tree.
- Phase 14B REPAIRED IN 14C: duplicate target motor_backend.c was malformed, target motor_backend.h duplicated generic context and returned false success, and stm32_motor_backend.c had unconditional OK stubs. Replace duplicate files with the canonical stm32_motor_backend pair; no hardware target build is modified.
- Phase 14C task: correct generic C backend and request boundary, make STM32 skeleton fail closed, register host tests, preserve existing C++ pipeline and all safety holds.
- API decisions: caller-owned contexts, explicit result/state/error, request with matching nonzero motor ID (registry assignment deferred), exact one SOURCE/SINK/FLOAT, 0..1000 permille inclusive, no implicit disable at zero. Status is a last observation, not current hardware proof. Hardware fault latches and blocks apply; no reset API. Context initialization is for fresh storage only. Controller ID zero is not reserved here. Callers serialize access. Stub returns UNSUPPORTED and cannot initialize or confirm a physical state.
- The incomplete C commutation_mapping/command/coordinator/hall_commutation drafts remain outside the build. No validated C command header exists; replace the unusable from_commutation_command draft with explicit role construction for this isolated contract. No motor alignment is guessed. Do not treat this as integrated with the working C++ SixStepDrive path. Resolve this integration boundary before Phase 16.
- Changed files: CMakeLists.txt; firmware/motor_control/motor_execution_request.{h,c}; firmware/motor_control/motor_backend.{h,c}; firmware/target/stm32g474re/stm32_motor_backend.{h,c}; tests/test_motor_backend.c; PROJECT_CONTEXT.md. Remove malformed duplicate firmware/target/stm32g474re/motor_backend.{h,c}.
- Tests: source and CTest registration added; NOT RUN in GitHub editing session. Local commands:
  ```sh
  cmake --preset host-debug
  cmake --build build --parallel
  ctest --test-dir build --output-on-failure
  python3 -m unittest discover -s tests -p test_motion_model.py
  ```
- Acceptance: [x] host configure/build succeeds (AppleClang 17.0.0.17000013); [x] motor_backend_tests actually runs and passes; [x] existing C++ tests and Python tests pass; [x] local output recorded here; [x] no hardware actuation performed by assistant. Fresh build directory not independently demonstrated; user ran configure/build in existing build directory.
- Local verification received for Phase 14C on 2026-11-30: `cmake --preset host-debug` configure/generate successful; `cmake --build build --parallel` 100% including C backend sources and test executable; `ctest --test-dir build --output-on-failure` 4/4 PASS (motor_backend_tests 0.23 s, host_motor_tests 0.14 s, hall_diagnostics_tests 0.15 s, six_step_drive_tests 0.14 s; total 0.66 s); `python3 -m unittest discover -s tests -p test_motion_model.py` 5/5 PASS. Evidence: user-supplied terminal output, not assistant-executed. Commit on main inspected: fe62c34ad49c569f9cd9e8fbdee3cc06af6e41aa; local HEAD not included in log. Host-only acceptance, not target build or physical safety evidence.
- Next prompt (after local test success): Phase 15A read-only TIM1 startup and gate safety audit. Read AGENTS.md, this checkpoint and exact STM32 target sources. Identify actual startup order, pin AF and polarity, timer CR1/CCER/BDTR/CR2/CCMR/CCR/ARR/CNT and break/off-state behavior from code and board documentation; mark unverified physical behavior UNKNOWN. No code change, register configuration, flash, or motor power. Record paths, findings, missing evidence, next prompt and checklist in PROJECT_CONTEXT.md. If Phase 14C tests fail, fix only those failures first.
- Workflow: assistant may implement and commit directly on GitHub when user authorizes; user tests locally. Every commit includes project-context update and subject <=50 characters. Preserve G1 HOLD.

---

## 1. How to use this document

1. Read this file before planning or changing project code.
2. Update the **Current Status**, **Checkpoint Log**, **Open Issues**, and **Next Actions** whenever work is completed or new evidence appears.
3. Do not silently convert a proposed design into an implemented feature.
4. Preserve explicit `HOLD` items until the required evidence is recorded.
5. Keep prompts to Continue/Codex small and sequential. The configured local model has limited capacity; ask it to inspect one focused area at a time.
6. Do not claim a test passed unless its command and result are recorded.
7. Do not claim hardware is safe merely because firmware builds, host tests pass, or a bench supply shows low current.

### Status vocabulary

- **DONE (reported):** The user reported implementation or test success; repository evidence has not necessarily been independently inspected.
- **IN PROGRESS:** Work has started but is not complete.
- **NOT STARTED:** Planned only.
- **HOLD:** Do not proceed until the stated evidence/condition is satisfied.
- **UNKNOWN / VERIFY:** Available conversation history does not establish the fact.

---

## 2. Project goal

Build a scalable, modular industrial motor-control system that can:

- Control one or more BLDC motors independently.
- Support multiple STM32 controller boards and multiple motor types.
- Add more motor/controller pairs (the longer-term target includes four independently controlled motors).
- Integrate non-motor subsystems such as cameras, LiDAR, and other sensors.
- Preserve integration with a legacy system.
- Keep hardware-specific code separate from reusable motor-control logic.
- Support host-side testing without requiring physical hardware.
- Make faults, requested states, and confirmed hardware states explicit.

The design should scale by adding motor instances, controller backends, and peripheral modules rather than duplicating application logic.

---

## 3. Current hardware baseline

### Main components

| Component | Current project hardware |
|---|---|
| MCU development board | STM32G474RE Nucleo |
| Motor-control expansion board | X-NUCLEO-IHM08M1 |
| Gate driver | L6398 three-phase gate-driver devices on the expansion board |
| Motor | Nanotec DB42S03 BLDC |
| Bench supply | Jesverty SPS-3010V |
| Debug/programming | ST-LINK / USB |

### Board and signal notes

- Nucleo JP5 was reported set to `5V-STLK`.
- TIM1 complementary-output mapping reported for the STM32G474RE:
  - U-HIN: PA8 / TIM1_CH1
  - U-LIN: PA7 / TIM1_CH1N
  - V-HIN: PA9 / TIM1_CH2
  - V-LIN: PB0 / TIM1_CH2N
  - W-HIN: PA10 / TIM1_CH3
  - W-LIN: PB1 / TIM1_CH3N
  - Reported alternate function: AF6.
- Do not use the earlier incorrect claim that these complementary outputs are AF0/AF1.
- Reported Morpho connector locations:
  - U-HIN: CN10-23
  - U-LIN: CN10-15
  - V-HIN: CN10-21
  - V-LIN: CN7-34
  - W-HIN: CN10-33
  - W-LIN: CN10-24
  - GND reference used in measurements: CN10-20
- Reported schematic signal path (actual fitted board population still unverified):
  - U-HIN CN10-23/PA8 → R56 → U22 pin 2
  - U-LIN CN10-15/PA7 → R58 → U22 pin 1
  - V-HIN CN10-21/PA9 → R64 → U20 pin 2
  - V-LIN CN7-34/PB0 → R67 → U20 pin 1
  - W-HIN CN10-33/PA10 → R70 → U21 pin 2
  - W-LIN CN10-24/PB1 → R72 → U21 pin 1
- This path assumes nominal 0-ohm links are fitted. Installed MB1191-C01 Rev C population has not been physically confirmed.

### Hall sensor observations

- A Hall-enabled firmware test was carried out with the motor disconnected from the supply and the board powered from USB/ST-LINK only, according to the user's report.
- Logical forward Hall sequence observed:
  `6 → 2 → 3 → 1 → 5 → 4`
- Reverse sequence was also observed.
- M9 report: 141 decoded readings reviewed, errors=0; direction transitions observed at counters 531 (forward) and 534 (reverse), reverse continued through 600.
- This establishes a reported logical sequence/direction observation only. It does **not** establish mechanical CW/CCW, phase alignment, commutation timing, or safe motor drive.
- Earlier idle measurements:
  - J3 +5V to GND: 5.0 V
  - A+, B+, Z+ to GND: 3.3 V
- Other Hall readings with the Hall cable connected were reported to change with rotation:
  - CN7-19 GND to CN7-17 PA15: 3.3 V at one observed point
  - CN10-20 GND to CN10-31 PB3: 0.5 V at one observed point
  - CN10-20 GND to CN10-25 PB10: 0.5 V at one observed point
- These readings do not, by themselves, prove all Hall signal voltage limits or input protection under every condition.

---

## 4. Hardware safety status — HOLD

> **G1 / motor power commissioning remains HOLD. Do not proceed to motor-powered PWM/commutation testing based only on software test success or the bench-supply display.**

### Why the hold exists

- PB10/H3 was previously flagged as a non-5V-tolerant MCU input. MCU input voltage compliance must be established, not inferred from idle readings.
- The six gate-input signals have not been proven to remain in a safe state through reset, startup, firmware fault, debugger disconnect, and power sequencing.
- DMM measurements at MCU connector-side pins are not proof of actual L6398 input voltage or MOSFET gate-to-source voltage.
- The L6398 input truth behavior noted in prior analysis:
  - HIN low and LIN high is the intended driver-off command.
  - HIN low and LIN low requests low-side conduction.
  - Logic thresholds previously noted: LOW up to 0.8 V; HIGH from 2.25 V (verify against the exact device datasheet/revision before relying on them).
  - Driver VCC UVLO turn-on was noted around 9–10 V (verify against exact datasheet).
- A low LIN measurement near 0 V is **not** proof of safe-off when driver VCC is present.
- The stock board's independent externally commanded gate-disable path has not been confirmed.
- An interposer with hardware-latched six-channel isolation, forced safe input levels, hardwired stop, external overcurrent trip latch, and manual reset was proposed. It is **not confirmed implemented**.
- A protection firmware target was built, but it does not itself establish a complete independent hardware safety path.

### Recorded gate-input measurements

With USB-only power, Jesverty disconnected, black probe at CN10-20 GND, the user reported:

| Signal | Connector | Reported reading |
|---|---|---:|
| U-HIN | CN10-23 | 0 V |
| U-LIN | CN10-15 | 0.05 V |
| V-HIN | CN10-21 | 0 V |
| V-LIN | CN7-34 | 0.05 V |
| W-HIN | CN10-33 | 0 V |
| W-LIN | CN10-24 | 0.05 V |

These are connector-side DMM readings under the stated USB-only condition. They do not prove transient/reset behavior, driver-side levels, or gate-source voltage.

### Bench supply observation

The user reported a later test at 10 V with a 0.5 A current limit. Output was initially OFF and then ON; the display showed approximately 0.07 A / 0.700 W, no CC indication, and no obvious smell, noise, or heating. This is not a validated safe-off test and is not authorization to run the motor.

### Safety prerequisites before motor-powered testing

The responsible hardware engineer must verify and document, using the exact board revision and component datasheets:

1. All Hall and control signal voltages are within MCU absolute maximum and recommended operating limits, including startup and fault cases.
2. Actual board resistor/link population and signal paths match the assumed schematic.
3. All six gate-driver inputs have defined safe levels during reset, boot, programming, watchdog reset, firmware crash, and loss of MCU power.
4. A hardware-independent inhibit/disable path exists and has been tested, or an equivalent reviewed safety design is implemented.
5. Overcurrent protection, trip path, latch behavior, and manual reset are verified.
6. PWM timer break/fault behavior and output polarity are validated on the actual hardware.
7. The motor is mechanically secured and power/current limits are established by a qualified test procedure.
8. The first energized tests use a documented, supervised, staged commissioning procedure.

Do not infer safety from a successful build, unit tests, UART output, low bench-supply current, or absence of visible heating.

---

## 5. Software architecture and reported implementation status

All entries below are based on user-shared development reports. Verify current repository contents and tests before relying on them.

### 5.1 Hall sensor module

Files:
- `firmware/motor_control/hall_sensor.c`
- `firmware/motor_control/hall_sensor.h`

Reported work:
- Hall sensor initialization and reading.
- Hall state validation; valid states 1..6, invalid states 0 and 7.
- Logical sequence validation, forward/reverse transition handling.
- Reset/init of transition history via `hall_reset_transition_history()` and `hall_init_transition_history()`.
- Tests for history independence.

Status: **DONE (reported); hardware sequence observed as described above.**

### 5.2 Commutation mapping

Files:
- `firmware/motor_control/commutation_mapping.c`
- `firmware/motor_control/commutation_mapping.h`

Reported work:
- Hall-state-to-sector mapping.
- Six sectors.
- Explicit mappings only; mappings initially unassigned.
- No automatic phase alignment or invented motor-specific mapping.
- Tests for valid/invalid/unassigned/explicit mapping.

Status: **DONE (reported); actual motor phase alignment remains NOT STARTED / UNKNOWN.**

### 5.3 Commutation command

Files:
- `firmware/motor_control/commutation_command.c`
- `firmware/motor_control/commutation_command.h`

Reported work:
- Sector-to-phase role command.
- Explicit SOURCE / SINK / FLOAT phase roles.
- Lookup returns explicit statuses.
- `commutation_command_validate()` checks exactly one SOURCE, one SINK, and one FLOAT.
- Invalid configurations are rejected.

Status: **DONE (reported).**

### 5.4 Hall-to-commutation integration

Files:
- `firmware/motor_control/hall_commutation.c`
- `firmware/motor_control/hall_commutation.h`
- `firmware/motor_control/commutation_coordinator.c`
- `firmware/motor_control/commutation_coordinator.h`

Reported work:
- Integrates Hall transition validation, mapping, command lookup, command validation, and safety API `is_safe()`.
- Explicit statuses for invalid Hall, unassigned sector/command, and invalid mapping.
- Failure paths return invalid output commands.
- Tests reportedly use actual module implementations and reset Hall transition history between tests.

Status: **DONE (reported); inspect integration and error paths before hardware use.**

### 5.5 Safety state machine

Files reported:
- `firmware/application/safety_state_machine.c`
- `firmware/application/safety_state_machine.h`
- `drive_state.hpp`
- `drive_state.cpp`
- `test_control.cpp`

Reported states include:
- Disabled
- Ready
- Active (software state only)
- FaultLatched

Status: **IN PROGRESS / VERIFY.** A software `Active` state must never be treated as proof that the hardware is physically driving safely.

### 5.6 Motor execution request

Files:
- `firmware/motor_control/motor_execution_request.h`
- `firmware/motor_control/motor_execution_request.c`

Reported work:
- `motor_execution_request_t`
- Initialization, validation, and construction from commutation command.
- Validates motor ID, phase-role combination, duty cycle 0..1000 permille, and request validity.
- Null pointer checks for request/command.
- Tests for valid/invalid motor ID, invalid duty, malformed roles, unassigned/malformed command, multiple IDs, and null pointers.

Status: **DONE (reported).**

### 5.7 Generic motor backend

Files:
- `firmware/motor_control/motor_backend.h`
- `firmware/motor_control/motor_backend.c`
- `tests/test_motor_backend.c` (reported test location; verify actual path)

Reported design:
- `motor_backend_context_t` includes motor ID, controller ID, initialization state, confirmed motor state, last operation result, last error, backend data, and operations-table pointer.
- `motor_backend_operations_t` callbacks: init, apply_request, disable, get_status.
- Callbacks return explicit operation results.
- Validates context, initialization, operations table, and requests.
- Updates confirmed state only after successful backend confirmation.
- Duty=0 is not implicitly treated as disable.
- No global mutable state or dynamic allocation.
- Backend selection is separate from execution.
- Host tests reportedly cover successful operations, invalid requests, missing callbacks, uninitialized contexts, execution failures, hardware faults, and independent contexts.
- Seven tests were reported passing in a later update.

Status: **IMPLEMENTED (reported); Phase 13D verification is the immediate next task.**

---

## 6. Important backend correctness requirements

The generic backend must preserve these invariants:

1. Failed initialization must never leave the context marked initialized.
2. Hardware faults must be recorded consistently and must never accidentally become `ACTIVE`.
3. Failed disable operations must not falsely report `DISABLED`.
4. Failed status retrieval must not overwrite the last confirmed state.
5. Missing callbacks must return explicit errors without dereferencing `NULL`.
6. Each motor context must remain independent.
7. Invalid requests must never reach backend callbacks.
8. Tests must cover success and failure paths, not just happy paths.
9. The test target must be registered with the build/test system (e.g. CMake/CTest, if used).
10. Requested state, last operation result, and last confirmed hardware state must remain distinct.

---

## 7. Roadmap

The roadmap below reflects the intended sequence, not a claim that the phases are complete.

| Phase | Scope | Status |
|---|---|---|
| 1–12 | Earlier foundational work (Hall, commutation, safety abstractions, execution request) | Reported complete in parts; verify repository |
| 13 | Generic motor backend | Implemented (reported) |
| **13D** | Read-only correctness review of generic backend and tests | **NEXT** |
| 13E | Fix only confirmed defects and add focused tests | Not started |
| 14 | STM32G474RE-specific backend architecture | Not started |
| 15 | TIM1 safe-output initialization and hardware-safe disable behavior | Not started / safety critical |
| 16 | Six-step commutation integration with explicit phase mapping | Not started |
| 17 | Fault protection integration (break inputs, overcurrent, fault latch, disable) | Not started / safety critical |
| 18 | Supervised, staged motor commissioning | HOLD |
| 19 | Multi-motor manager/registry and independent motor instances | Planned |
| 20 | Peripheral subsystem integration (camera, LiDAR, sensors, legacy system) | Planned |

### Architecture direction for scalability

Keep these layers separate:

- **Application / system manager:** owns lifecycle, policies, and orchestration.
- **Motor manager / registry:** maps stable `motor_id` values to controller instances and backend contexts.
- **Generic motor-control API:** hardware-independent requests, states, results, and errors.
- **Motor backend interface:** common operations table and per-instance context.
- **Controller-specific backend:** STM32G4 or future MCU-specific implementation.
- **Board / power-stage layer:** exact inverter, gate-driver, pin, timer, and protection configuration.
- **Peripheral subsystem interfaces:** camera, LiDAR, sensors, communications, etc.
- **Legacy integration boundary:** explicit adapter/API; avoid coupling legacy code directly to STM32 register-level drivers.

For multiple motors:
- Each motor must have its own context and state.
- A controller may own one or more motor channels, but the mapping must be explicit.
- Never use a single global “current motor” state.
- Identify both `motor_id` and `controller_id`.
- Define resource ownership (timers, ADCs, DMA, GPIO, interrupts, communication buses).
- Define fault containment: a fault on one motor should not silently corrupt another motor's state.
- Add tests with at least two independent mock motor contexts before physical multi-motor work.

For other peripherals:
- Use subsystem-specific interfaces and lifecycle/state models.
- Keep camera/LiDAR/sensor drivers out of the motor-control module.
- Integrate through an application-level manager or message/API boundary.
- Define timestamping, data ownership, error reporting, and communications explicitly.

---

## 8. Historical next action — Phase 13D (not the current execution queue)

Do not start STM32 backend or hardware code until the generic backend review is complete.

### Prompt 1 — read-only review

Copy this prompt into Continue/Codex:

```text
Review the existing generic motor backend implementation. Do not modify any files.

Inspect only:
- firmware/motor_control/motor_backend.h
- firmware/motor_control/motor_backend.c
- the motor backend host test file (locate its exact path)
- the build/test configuration needed to confirm the test is registered

Check these requirements against the actual code and tests:

1. Initialization failure never leaves the context marked initialized.
2. Hardware faults are recorded consistently and cannot accidentally become ACTIVE.
3. Failed disable operations do not falsely report DISABLED.
4. Failed status retrieval does not overwrite the last confirmed state.
5. Missing callbacks return explicit errors without dereferencing NULL.
6. Each motor context remains independent.
7. Invalid requests never reach backend callbacks.
8. Tests cover each behavior, including failure paths.
9. The motor backend test is registered and actually runs through the project test system.

For every finding:
- Give file and line numbers.
- Quote or summarize the exact relevant branch.
- State whether the requirement is PASS, FAIL, or NOT TESTED.
- Distinguish a code defect from a missing test.
- Do not infer behavior that is not visible in the code.

Do not edit files, refactor, rename APIs, or touch STM32 hardware code.
Finish with a concise list of confirmed defects and missing tests.
```

### Prompt 2 — only after Prompt 1 identifies findings

```text
Using the findings from the previous read-only review, fix only confirmed defects and add only the focused tests needed to cover them.

Constraints:
- Preserve the existing public API unless a specific defect cannot be fixed otherwise; explain first if an API change is unavoidable.
- Keep the generic backend hardware-independent.
- Do not add STM32 register access, PWM, GPIO, HAL calls, or hardware-specific behavior.
- Do not add global mutable state or dynamic allocation.
- Keep requested state separate from last confirmed state and operation result.
- Ensure failed operations never falsely update the confirmed state.
- Ensure invalid requests never invoke backend callbacks.
- Add focused tests for every corrected failure path.
- Run the relevant host test target and report the exact command and result.
- List every changed file and explain each change.
- Do not flash firmware or perform hardware tests.
```

After Phase 13D/13E, inspect the final generic backend and only then design Phase 14.

---

## 9. Next phases — implementation guidance

### Phase 14 — STM32 backend architecture

Goal: implement a controller-specific backend that satisfies the generic interface without changing generic logic.

Before coding:
- Inspect the existing project tree, build system, STM32 HAL/CMSIS setup, clock configuration, board pin definitions, and current startup code.
- Identify resource ownership and the exact X-NUCLEO-IHM08M1 revision.
- Define backend context and operations mapping.
- Keep hardware initialization separate from enabling PWM.
- Default to outputs disabled and fault-latched/disabled state.
- Add host-testable logic where possible; isolate register/HAL-specific code.

Do not enable PWM or energize the inverter in this phase.

### Phase 15 — TIM1 safe-output setup

Goal: implement deterministic startup and disable behavior for the six complementary TIM1 outputs.

Must specify:
- Pin AF configuration and polarity.
- Timer channel/complementary channel setup.
- Dead-time configuration based on actual power-stage requirements.
- Break input and off-state behavior, where supported and correctly wired.
- Output idle levels and behavior while GPIO/AF is transitioning.
- Reset, startup, watchdog, and fault behavior.
- A hardware-independent inhibit path.

Do not assume the schematic path or fitted links without confirming the actual board revision/population.

### Phase 16 — six-step commutation

Goal: connect Hall state → validated sector → explicit phase command → backend request.

Must not guess phase alignment. The mapping between Hall states, motor phases, direction, and commutation sectors must be established by a controlled and reviewed commissioning procedure.

### Phase 17 — fault protection

Goal: integrate overcurrent and hardware fault paths into a latched, fail-safe system.

Verify actual CPOUT, BKIN/BKIN2, comparator, and board routing against the exact schematic and physical board. A software fault flag alone is not an independent hardware inhibit.

### Phase 18 — supervised commissioning

Only begin after the safety hold prerequisites in Section 4 are verified and documented. Use a staged test plan with a qualified operator, secured motor, defined limits, and emergency stop. No unreviewed “just try PWM” step.

### Phase 19 — multi-motor support

- Introduce motor manager and registry.
- Add stable motor and controller IDs.
- Add two-mock-motor independence tests.
- Define scheduling, resource allocation, and per-motor fault isolation.
- Scale to four motor/controller channels only after one-channel behavior is validated.

### Phase 20 — cameras, LiDAR, sensors, and legacy system

- Define independent subsystem interfaces.
- Keep peripheral-specific drivers separate from motor control.
- Define application-level integration and legacy adapter boundary.
- Specify communication transport, data timestamps, health monitoring, and failure handling.
- Add simulated/host tests for integration contracts.

---

## 10. Historical checkpoints and measurements

This section preserves notable user-reported checkpoints. It is not a substitute for original logs.

### Hall validation / M9

- Hall-enabled image was reportedly flashed after explicit approval and with Jesverty disconnected / ST-LINK USB-only.
- OpenOCD reported Verified OK.
- UART heartbeat observed.
- Forward/reverse logical direction transitions observed.
- 141 decoded readings reviewed; errors=0.
- Mechanical CW/CCW not assigned.
- Hall sequence reported pushed to the repository.

### Inverter-protection target

Reported target:
`firmware/target/stm32g474re/inverter_protection/`

- Built using Arm GNU Toolchain 15.2.Rel1.
- ELF size reported as 660 bytes.
- Map/disassembly reportedly showed startup plus a TIM1 disable routine only.
- Routine resets TIM1 and clears CR1, CCER, BDTR, AF1, AF2.
- MOE/AOE/counter/channel outputs/BREAK enables reportedly remain off.
- No GPIO/comparator/PWM initialization.
- This is not proof of physical gate-driver safe-off or independent hardware protection.

### Power-stage and fault routing notes

Prior analysis reported:
- CPOUT active-low overcurrent indication; schematic path to CN10-12 / PA12 (TIM1 ETR) was proposed.
- Candidate BKIN CN10-13 / PA6 and BKIN2 CN10-14 / PA11; actual fitted paths unverified.
- Possible COMP3 internal path.
- No confirmed enabled BREAK/comparator path.
- No confirmed stock independent externally commanded gate-disable path.
- Proposed interposer/hardware latch remains a proposal until implementation and test evidence exist.

### Mechanical / wiring notes

- J9 was reported open.
- J1 was reported fixed.
- Motor was reported mechanically secured.
- User reported connecting Hall cable and motor to J16.
- These are historical user reports; re-check actual wiring before any future power-up.

---

## 11. Repository evidence to collect

When resuming, inspect the actual repository and update this list:

- [ ] `git status --short` and current branch/commit.
- [ ] Current directory tree and build instructions.
- [ ] Actual paths for all modules listed in Section 5.
- [ ] Actual path and registration of `test_motor_backend`.
- [ ] Exact host test command and full result.
- [ ] Compiler/toolchain versions and build configuration.
- [ ] Existing STM32 target(s), linker scripts, startup files, HAL/CMSIS versions.
- [ ] Exact board revision and schematic revision.
- [ ] Actual board resistor/link population relevant to gate and Hall signals.
- [ ] Original UART/Hall test log and M9 commit hash.
- [ ] Original inverter-protection build log, ELF/map/disassembly, and source.
- [ ] Any existing safety review or test procedure.

Do not fabricate missing commit hashes, test commands, file paths, or measurement conditions.

---

## 12. Working rules for AI coding assistants

Use these rules in Continue/Codex prompts:

- Inspect before editing.
- One phase and one bounded task per prompt.
- State exact files in scope.
- Explicitly state files and features out of scope.
- Do not perform broad refactors.
- Do not invent hardware pin mappings, motor phase alignment, Hall order, polarity, or safety behavior.
- Do not modify public APIs without explaining why.
- Preserve explicit error returns and failure-path handling.
- Add tests for both success and failure.
- Run tests and report exact commands/results.
- Report changed files and line references.
- Never flash or energize hardware unless the user explicitly requests it and the required safety prerequisites have been met.
- A passing host test is software evidence only, not hardware safety evidence.

### Required completion report format

```text
Task:
Files inspected:
Files changed:
Implementation summary:
Tests run (exact commands):
Test results:
Unverified assumptions:
Safety impact:
Remaining issues:
Recommended next step:
```

---

## 13. Historical snapshot (2026-11-30; superseded by current bench status above)

**Where we are now:**

- Hall sensing and logical sequence validation: reported implemented and observed.
- Commutation mapping/command/coordinator: reported implemented; motor-specific phase alignment remains unresolved.
- Execution request abstraction: reported implemented.
- Generic motor backend: reported implemented; correctness review is the immediate next task.
- STM32-specific backend: not started.
- Safe TIM1 output implementation and complete hardware inhibit: not established.
- Closed-loop / powered motor operation: not established.
- Multi-motor runtime: planned, not implemented/verified.
- Camera/LiDAR/sensor/legacy integration: planned, not implemented/verified.
- Hardware commissioning: **HOLD**.

**Next action:** Run the Phase 13D read-only review prompt in Section 8. Bring its complete report back, then fix only confirmed defects and missing tests. Do not skip ahead to PWM or motor-powered testing.

---

## 14. Change log

| Date | Update |
|---|---|
| 2026-11-30 | Initial persistent project context reconstructed from available shared project conversation history. Captures reported implementation, hardware observations, safety hold, roadmap, and next prompts. |



---

## 15. Historical phase prompts and completion checklists (13D onward)

Retained as the historical execution queue; use the current bench status above for new work. Complete one prompt at a time; paste the result into this document's checkpoint log and update the status before moving on. Prompts are deliberately narrow for a small local model. Do not treat checklist completion as hardware safety approval.

### Phase 13D — Generic backend review (read-only)

**Checklist**
- [ ] Review context initialization and failed-init behavior.
- [ ] Review state/result/error recording.
- [ ] Review disable and status callback failure behavior.
- [ ] Review NULL/missing callbacks and invalid requests.
- [ ] Review per-instance independence.
- [ ] Review test registration and actual execution.
- [ ] Record findings with file/line references.

Use the read-only prompt in Section 8. Stop and report.

### Phase 13E — Fix review findings only

**Checklist**
- [ ] Address only confirmed Phase 13D defects.
- [ ] Add targeted regression tests.
- [ ] Run the exact host test target and project test suite as appropriate.
- [ ] Record commands, outcomes, changed files, and residual issues.

Use Prompt 2 in Section 8. Stop and report; no hardware testing.

### Phase 14A — Inspect STM32 target and backend integration plan (read-only)

**Prompt**
```text
Read PROJECT_CONTEXT.md first. Inspect the repository's existing STM32G474RE target and build structure to plan the controller-specific motor backend.

Scope: target files, HAL/CMSIS setup, clock/startup configuration, linker/build files, existing platform interfaces, and motor backend interface. Do not edit files.

Identify:
- the actual target entry point and build target;
- which peripherals/resources are already configured or owned;
- how backend callbacks could be implemented without changing the generic API;
- files that would need changes in a minimal implementation;
- what remains unverified on the physical board.

Do not initialize or enable PWM, do not flash, and do not energize hardware. Return a concise evidence-based plan with paths and line references. Stop after the report.
```

**Checklist**
- [ ] Actual build and target paths identified.
- [ ] Resource conflicts/ownership documented.
- [ ] Minimal backend plan documented.
- [ ] No code changed.

### Phase 14B — Backend skeleton only (no actuation)

**Prompt**
```text
Implement only the STM32G474RE-specific backend skeleton planned and approved from the previous inspection. Read PROJECT_CONTEXT.md and the inspection report first.

Scope is limited to backend context, operations/callback wiring, and build integration necessary for a compileable backend skeleton. Preserve the generic motor backend API. All hardware operations must remain non-actuating stubs or return an explicit NOT_READY/UNSUPPORTED result as appropriate. Do not configure PWM pins or timers, enable outputs, flash, or energize the board.

Add host-testable tests for callback dispatch, unsupported/not-ready behavior, and instance/context handling where feasible. Run the relevant host/build tests. Report exact commands and changed files. Stop.
```

**Checklist**
- [ ] Backend compiles and integrates with generic interface.
- [ ] Stub callbacks cannot energize hardware.
- [ ] Host tests cover the skeleton.
- [ ] No PWM/output enable/flash performed.

### Phase 15A — TIM1 and output safety design review (read-only)

**Prompt**
```text
Read PROJECT_CONTEXT.md. Conduct a read-only review of the current STM32G474RE TIM1 configuration, six complementary output pin configuration, reset/startup behavior, and available break/inhibit circuitry. Cite exact source paths/lines and datasheet/schematic evidence available in the repository.

Do not edit files or configure/enable PWM. Do not assume board link population or protection routing is verified. Identify unresolved safety-critical questions and propose a minimal implementation plan that keeps all outputs disabled. Stop after the report.
```

**Checklist**
- [ ] Timer/pin setup traced from actual source.
- [ ] Startup, reset and disable behavior described.
- [ ] Break/inhibit routing and population evidence or gaps documented.
- [ ] Dead-time/polarity/off-state requirements based on verified source or marked unknown.
- [ ] Review report; no actuation.

### Phase 15B — Safe-output initialization implementation (software only)

**Prompt**
```text
Implement only the reviewed deterministic safe-output initialization and disable path for the STM32G474RE TIM1 motor outputs.

Read PROJECT_CONTEXT.md and the Phase 15A report. Follow only verified board/source details; if any required polarity, dead-time, break routing, or off-state fact is unresolved, do not guess—leave that item unimplemented and report the blocker.

Keep PWM outputs disabled and prohibit any duty/commutation activation. Add tests for host-testable logic and build the STM32 target. Do not flash or energize hardware. Report exact commands, changed files, unresolved items, and stop.
```

**Checklist**
- [ ] Safe startup/disable code only implemented from verified details.
- [ ] Output-enable path remains prohibited/unreachable in this phase.
- [ ] Build and host tests reported.
- [ ] Hardware validation remains pending.

### Phase 16A — Six-step integration review and mapping plan (read-only)

**Prompt**
```text
Read PROJECT_CONTEXT.md. Review the current Hall validation, sector mapping, commutation command, execution request, generic backend, and STM32 backend skeleton. Do not edit files.

Trace the data flow and identify gaps preventing a complete six-step request path. Explicitly identify what motor-specific Hall-to-phase alignment information is missing and which interfaces should connect the modules. Do not infer or assign a phase mapping. Do not configure/enable PWM or test on hardware. Return a file/line-referenced plan and stop.
```

**Checklist**
- [ ] Software path and interface gaps traced.
- [ ] Motor-specific mapping remains explicitly unassigned until evidence exists.
- [ ] No code/hardware changes.

### Phase 16B — Six-step request-path integration (actuation prohibited)

**Prompt**
```text
Implement only the hardware-independent integration of the existing Hall-to-commutation logic with motor execution requests and backend dispatch, based on the approved Phase 16A plan.

Read PROJECT_CONTEXT.md. Preserve unassigned motor mapping and fail closed: invalid Hall, missing mapping, invalid command, fault, or unavailable backend must not result in an actuation request. Do not add a real phase mapping, PWM activation, GPIO/timer actuation, flash, or hardware testing.

Add host tests for valid software-path dispatch using mock callbacks and failure-path rejection. Run tests and report exact commands, files changed, assumptions, and stop.
```

**Checklist**
- [ ] Software request path integrated with mock backend.
- [ ] Fail-closed error cases covered.
- [ ] Motor mapping still unassigned pending motor-specific evidence.
- [ ] No hardware actuation.

### Phase 17A — Fault and inhibit architecture review (read-only)

**Prompt**
```text
Read PROJECT_CONTEXT.md. Inspect the existing software fault/state handling and available STM32G474RE/board fault signals and protection target. Review the repository evidence for comparator, overcurrent, timer-break, and external inhibit paths.

Do not edit files, guess board routing, enable comparator/break/PWM, flash, or energize hardware. Separate verified facts from assumptions. Identify fault-latch/reset requirements, hardware-independent inhibit gaps, and a minimal testable integration plan. Cite paths/lines and available schematics. Stop.
```

**Checklist**
- [ ] Fault sources and routes verified or explicitly unknown.
- [ ] Latch, disable and reset behavior requirements documented.
- [ ] Independent inhibit status clearly assessed.
- [ ] No code or hardware changes.

### Phase 17B — Software fault integration (simulation/mock only)

**Prompt**
```text
Implement only the approved software fault-handling integration from Phase 17A using host-testable interfaces or mock fault inputs.

Read PROJECT_CONTEXT.md and the Phase 17A review. Faults must latch as defined, inhibit backend requests, and require the specified explicit reset path. Do not implement unverified register/routing assumptions, enable PWM, flash, or test on hardware.

Add host tests for fault detection input, latching, inhibited dispatch, reset policy, and independent motor/context behavior if applicable. Run tests, report exact commands/files/results and stop.
```

**Checklist**
- [ ] Fault latch and inhibit behavior testable in host environment.
- [ ] Fault cannot be cleared implicitly.
- [ ] Hardware trip path remains separately unverified until bench evidence.
- [ ] No hardware actuation.

### Phase 18 — Hardware commissioning (HOLD; no coding prompt authorizes it)

**Checklist / gate**
- [ ] All Section 4 prerequisites verified by a qualified hardware reviewer against exact hardware and component revisions.
- [ ] Signal voltages, board population, safe gate state, break/inhibit, overcurrent trip/latch, reset behavior, and timer output behavior have evidence.
- [ ] Reviewed written procedure, emergency stop, mechanical restraint, instrumentation and test limits prepared.
- [ ] Risk review and supervised test approval documented.

**Prompt once gate is satisfied**
```text
Read PROJECT_CONTEXT.md and the completed safety-review/commissioning documents. Do not improvise a test sequence. Review the approved written procedure for completeness and consistency only, list remaining gaps, and stop. No firmware changes, flash, or hardware action.
```

A separate approved procedure and qualified supervision are required for any actual energized test. This context document is not that procedure.

### Phase 19A — Multi-motor manager design (read-only)

**Prompt**
```text
Read PROJECT_CONTEXT.md. Inspect the generic backend and motor execution interfaces and the current application architecture. Design (but do not implement) a small motor registry/manager supporting multiple independent motor IDs and controller IDs, initially using mock backends.

Specify lifecycle, ownership, dispatch, fault containment, duplicate/invalid registration behavior, resource ownership boundaries, and test cases. Keep it hardware-independent; do not touch PWM or hardware. Cite actual files and report a minimal implementation plan. Stop.
```

**Checklist**
- [ ] API/design proposal reviewed.
- [ ] IDs and resource ownership defined without global current-motor state.
- [ ] Isolation and test strategy documented.

### Phase 19B — Mock multi-motor manager implementation

**Prompt**
```text
Implement the approved hardware-independent motor registry/manager using mock backends only. Read PROJECT_CONTEXT.md and the approved Phase 19A plan first.

Support explicit motor/controller IDs, independent contexts, registration/lookup, and clear error handling for duplicate, missing, or invalid entries. Do not add hardware actuation, PWM, or STM32 register code.

Add tests with at least two motors proving independent state, dispatch, failures and fault containment. Run tests and report exact commands, changed files and results. Stop.
```

**Checklist**
- [ ] Manager and registry implemented within approved scope.
- [ ] Two-or-more instance independence tested.
- [ ] Fault isolation tests pass.
- [ ] No hardware control added.

### Phase 20A — Peripheral and legacy integration design (read-only)

**Prompt**
```text
Read PROJECT_CONTEXT.md and inspect the repository's application/system architecture and communications interfaces. Design integration boundaries for camera, LiDAR, other sensors, and the legacy system without changing code.

Specify subsystem lifecycle, data/API ownership, timestamps, communications, health/fault reporting, threading or scheduling assumptions, and how the motor system is kept independent. Do not implement drivers or hardware integrations. Cite actual repository evidence and identify assumptions. Stop.
```

**Checklist**
- [ ] Subsystem interfaces and ownership proposed.
- [ ] Legacy boundary/adaptor proposal documented.
- [ ] Health, data and scheduling assumptions explicit.
- [ ] No code changes.

### Phase 20B — Integration contract scaffolding (host-only)

**Prompt**
```text
Implement only the approved host-testable subsystem integration contracts from Phase 20A (interfaces and mock implementations/tests). Do not implement camera/LiDAR/sensor hardware drivers, communications hardware, or legacy-system modifications.

Read PROJECT_CONTEXT.md and the approved design first. Keep contracts decoupled from motor-control internals. Add host tests for interface lifecycle, mock data, errors, and integration boundaries. Run tests and report commands, files and results. Stop.
```

**Checklist**
- [ ] Host-only interfaces/contracts implemented.
- [ ] Mock tests cover lifecycle and error handling.
- [ ] Hardware/legacy integration remains explicitly planned, not claimed complete.

### Checkpoint update template

Append a dated entry after each phase:
- Phase and prompt ID:
- Report / findings:
- Files changed:
- Exact test commands and results:
- Verified vs reported vs unknown:
- Remaining blockers:
- Current status:
- Next prompt:

