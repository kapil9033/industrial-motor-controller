# M55 staged motor-control test target

## Bench first-spin build (branch `bench/motor-run-first-spin`)

The default image is unchanged: output-disabled, `START` answers `OUTPUT BUILD DISABLED`.
To let the motor run on the bench, build with the output switch ON (the only place the
switch is defined is this target's CMakeLists.txt):

```sh
cmake -S firmware/target/stm32g474re/motor_run_test \
  -B build/stm32g474re-motor-run-bench \
  -DM55_ENABLE_MOTOR_OUTPUT=ON \
  -DM55_BENCH_DUTY_PERCENT=5 -DM55_BENCH_MAX_RUN_MS=5000 -DM55_BENCH_HALL_STALE_MS=500
cmake --build build/stm32g474re-motor-run-bench --parallel
```

Flash with the OpenOCD command below (use the bench build directory), open USART2
(115200 8-N-1) and send uppercase lines:

| Line | Effect |
|---|---|
| `STATUS` | prints OUTPUT_BUILD_ENABLED, ARMED, FAULT, HALL, MOE, INIT_FAIL_MASK |
| `START` | applies Hall six-step PWM at the fixed bench duty |
| `STOP` | disables all outputs immediately |

What this build does and does not do:

- Operator `START` is the authorization. The staged qualification items (independent
  inhibit, ADC calibration, hardware overcurrent trip, bus monitor, mechanical guard,
  current loop) are **waived and unverified**; see the "BENCH-ONLY WAIVER" comment in `main.cpp`.
- Still active: BKIN/BIF/AF1 polling every loop (a trip forces outputs off), adapter duty
  cap equal to `M55_BENCH_DUTY_PERCENT` (1..20 %), automatic stop after `M55_BENCH_MAX_RUN_MS`,
  and a stop plus latched `FeedbackStale` fault if no Hall transition occurs for
  `M55_BENCH_HALL_STALE_MS` (stall / lost Hall). A latched fault is cleared by resetting the board.
- Direction is logical forward. There is no speed or current regulation. Duty is
  not a current limit: use a current-limited supply and an unloaded, guarded motor.
- If `START` prints `NOT QUALIFIED`, read `INIT_FAIL_MASK` (bit 0 clock select, 1 clock
  readback, 2 timer readback, 3 BREAK GPIO route, 4 latched BREAK/BIF, 5 phase GPIO route).


Hall GPIO sampling is controlled by `M55_ENABLE_HALL_GPIO`, which defaults to
`ON` to support the previously captured DB42S03 Hall sequence. It configures
PA15/PB3/PB10 as inputs and reports changed states on USART2 at 115200 8-N-1.
The PA5 LED toggles every 0.5 seconds; USART2 reports a one-second
`HEARTBEAT #` count. There is no target UART receive/START-command path;
`start_requested` defaults false. Disable Hall GPIO with
`-DM55_ENABLE_HALL_GPIO=OFF`.
The start-attempt path queues nonblocking USART2 status lines if explicitly
requested by future target code. Serial output uses 115200 baud, 8-N-1.
`uart_queue_debug_u32(label, value)` queues decimal values as
`label=value`; the target reports `HALL_RAW` on Hall transitions and logs
`armed` and `start_requested` during a start attempt. Debug lines are buffered
for nonblocking transmission; queue overflow increments `debug_report_drops`.

## Timer and polarity configuration

The target selects HSI16 and APB2 `/1`; TIM1 is configured for
`PSC=0`, `ARR=799`, hence nominally `16 MHz / 800 = 20 kHz` (50 us).
The prior idle-diagnostic image had HSI16, `PSC=0`, `ARR=799` in its register
readback. This target's configuration still requires its own build/register
verification; neither readback establishes oscillator accuracy.

PA8/PA7, PA9/PB0 and PA10/PB1 are configured as TIM1 AF6 complementary
channels. HIN is active high and LIN active low. The intentional off command
is therefore HIN low / LIN high; the output-state configuration sets OSSI and
OSSR, active-low BKIN (`BKE=1`, `BKP=0`), and `AOE=0`. With the default
`M55_TIM1_DEADTIME_DTG=32`, the configured linear DTG value is 2.0 us at
16 MHz with CKD `/1`; the nominal default BDTR value is `0x1C20` with MOE
clear. This is a conservative software candidate only, not a validated
power-stage deadtime. Confirm the installed board's BKIN route and actual
driver-side levels before relying on any timer or break behavior.

## Software-only commutation preview

The DB42S03 profile's `physical_mapping_qualified` flag reflects the user's
reported physical phase/Hall verification. The repository does not contain
the measurement record or six driver-side gate-waveform evidence; mechanical
CW/CCW remains unassigned. The target samples Hall GPIO for telemetry and feeds
those samples to the drive state machine. A separate software commutation
preview publishes its selected profile pattern in
`motor_run_test_observation`. A debugger may set
`motor_run_preview_hall_state` to one of `6, 2, 3, 1, 5, 4`; set
`motor_run_preview_direction` to `0` for observed logical forward or `1` for
reverse. `preview_pattern` packs each phase into two bits (`HIN=bit 0`,
`LIN=bit 1`), with U in bits 1:0, V in 3:2, and W in 5:4. The preview verifies
software table selection only; it is not a powered alignment or phase-mapping
test.

`motor_run_test_observation` exposes clock and timer register readbacks,
BKIN/BIF and MOE state, initialization/configuration status, candidate Hall
state, sampled Hall state/validity/direction/transition and error counts,
telemetry drops, heartbeat count, pattern, and configured timing constants.
`timer_register_mismatch_latched` is sticky and indicates unexpected TIM1/GPIO
configuration. The nominal timer clock value is a code constant, not an
independent frequency measurement.

## Staged control architecture and current status

The host-side application scaffold defines three actuation stages after
observation:

1. **Hall six-step bring-up:** a validated Hall/phase table drives six-step
   commutation. Current measurement, a software current limit, a hardware
   overcurrent trip, a verified independent inhibit, and bounded duty/speed
   and run-time limits are prerequisites. Duty alone is not current limiting.
2. **Inner current loop:** consume a bounded current-amplitude request and
   produce a bounded duty request using calibrated current feedback. The
   existing velocity controller reports `iq_command_a`, but that value is not
   yet wired to this six-step path; define its torque/current interpretation
   before connecting it. It must not be treated as a dq/FOC Iq command without
   the corresponding transforms.
3. **Outer speed loop and commands:** convert a bounded speed request to a
   current request, then pass it through the current loop. The host parser
   accepts `START`, `STOP`, `SPEED_RPM <integer>`, and `CLEAR_FAULT`. The
   request state starts stopped; setting speed never starts the motor, and a
   fault clear requires both normal hardware conditions and explicit operator
   acknowledgement.

The configuration types in
[`motor_run_configuration.hpp`](../../../application/include/application/motor_run_configuration.hpp)
make ADC pin/channel, shunt/gain/offset/reference, PWM sample timing, trip
route/polarity/threshold, inhibit, and operating-limit values explicit.
Unverified fields default incomplete, and `complete_for()` rejects actuation
stages until their prerequisites are verified. The 12 V bus, 0.5 A continuous
and 1.0 A transient supply caps are recorded from the bench definition, but
transient duration, phase-current limits, duty, speed, acceleration, and
maximum run time, Hall-stale timeout, and UART command timeout remain unset.
These software values do not configure or verify the bench supply. The
current-feedback timeout is also unset. Motor/driver rating review does not
establish phase-current limits, ADC calibration, current-loop gains, or a safe
duty.

The completeness validator currently rejects values above 1.0 A phase
transient, 20% duty, and 1000 rpm. These are software ceilings, not verified
safe operating settings; the user-reported datasheet review did not supply
approved run values.

`SixStepCurrentController` in
[`six_step_current_controller.hpp`](../../../motor_control/include/motor_control/six_step_current_controller.hpp)
maps a nonnegative current-amplitude request and calibrated measured current
amplitude to a duty request using a bounded PI controller. It rejects
unvalidated gains, out-of-range commands, over-limit or stale feedback, and
returns a disabled output for a zero-current request. It does not derive
commutation direction from current sign. The controller integrates using its
configured period; its future caller must schedule it accordingly and provide
current-sample age. The target does not yet acquire ADC feedback or call this
controller, so no numerical gains or current-to-duty mapping have been guessed.

The host `MotorRunExecutor::report_fault()` path latches software faults,
commands output-disable, and prevents re-arm until the normal-hardware and
operator-acknowledgement clear path succeeds. `FeedbackStale` is available for
a future Hall/feedback timeout monitor. The target does not yet run that
monitor, ADC conversions/current limit, UART receive/parser/command dispatch,
or either closed loop. BKIN and the independent inhibit remain unverified.
The target now leaves PWM settings unset, derives arm prerequisites from an
empty staged configuration, and defaults to no start request. It therefore
does not issue a run command; this is a runtime guard, not a compile-time
output lock.


## Build

The commands below use the Arm GNU Toolchain 15.2.Rel1 installed at the
user-local path on this development machine. If it is installed elsewhere,
change `ARM_TOOLCHAIN_BIN` to that installation's complete `bin` directory.
Run from the repository root:

```sh
ARM_TOOLCHAIN_BIN="$HOME/Library/Application Support/Arm/arm-gnu-toolchain-15.2.rel1-darwin-arm64-arm-none-eabi/bin"
export PATH="$ARM_TOOLCHAIN_BIN:$PATH"

arm-none-eabi-g++ --version  # Confirm the required 15.2.Rel1 compiler is first on PATH.

cmake -S firmware/target/stm32g474re/motor_run_test \
  -B build/stm32g474re-motor-run-test-15.2 \
  -DM55_ENABLE_HALL_GPIO=ON \
  -DM55_TIM1_DEADTIME_DTG=32
# -S selects this target's CMake source directory.
# -B selects a fresh build directory so stale cached compiler paths are not reused.
# -DM55_TIM1_DEADTIME_DTG=32 sets the candidate linear TIM1 deadtime value (2 us at HSI16).

cmake --build build/stm32g474re-motor-run-test-15.2 --parallel
# --build uses the CMake files created above; --parallel allows parallel compilation.

arm-none-eabi-size build/stm32g474re-motor-run-test-15.2/stm32g474re_motor_run_test.elf
# Report the ELF's text/data/BSS sizes using the same toolchain bin directory.

arm-none-eabi-objdump -d build/stm32g474re-motor-run-test-15.2/stm32g474re_motor_run_test.elf
# Disassemble the ELF for review; confirm the default image has no MOE-setting path.
```

The target compiles with physical output disabled by the single definition in CMakeLists.txt. The source retains a candidate active adapter path, excluded from the current build. Do not flash or execute it under G1 HOLD. A
successful build is not evidence that the hardware route, deadtime, current
mapping, or motor mapping is qualified.

## Flash command — approval required

Prepared only. Do not flash without separate explicit approval.

```sh
openocd \
  -f interface/stlink.cfg \
  -f target/stm32g4x.cfg \
  -c "program build/stm32g474re-motor-run-test-15.2/stm32g474re_motor_run_test.elf verify reset exit"
# -f interface/stlink.cfg selects the ST-Link programmer interface.
# -f target/stm32g4x.cfg selects the STM32G4 target configuration.
# -c passes OpenOCD commands: program the ELF, verify flash contents, reset the MCU, then exit.
```

## UART receive and command source (2026-12-09)

USART2 now accepts bounded uppercase ASCII lines via PA3 RX, using existing UART baud configuration. START is dispatched independently of Hall edges and rejected with START BLOCKED: NOT QUALIFIED under current configuration; no operator authorization is inferred. STOP requests disable; STATUS queues ARMED, FAULT, HALL and MOE. CR/LF accepted; malformed/overlong/error frames discarded and output disable requested. No automatic retry, no duty or speed commands, no change to physical qualification, no UART command timeout implementation. TX queue may drop responses; status is not electrical feedback. Earlier statements that RX/parser/START source are absent are superseded. Build and target execution not verified; G1 HOLD, no flash. Host parser test registered as motor_command_parser_tests.

## Feedback acquisition and preview (2026-12-09)

Supersedes earlier output-build setting: M55_ENABLE_MOTOR_OUTPUT is now 0 in this target. G1 HOLD remains; do not flash. Optional M55_ENABLE_ADC_OBSERVATION (default OFF) builds raw ADC1 sequential acquisition of PA0/PC1/PC0 (channels 1/7/6, DS12288 Rev6 table12). Source: https://www.st.com/resource/en/datasheet/stm32g474re.pdf and RM0440 Rev9 sections 21.4.6–9 (text reviewed, screenshot unavailable). Raw observations are not synchronized current feedback. DWT nominal HSI16 timestamps support Hall speed observation, not verified deadlines; debug halt or missed wraps invalidate timing assumptions. FeedbackLoop is calculation-only and receives zero target demand and incomplete configuration. No PWM dispatch, no qualified gains or calibration invented. Actual synchronized ADC and physical current/speed regulation remain pending. Tests added, not run here.

## First rotation scope and single build flag (2026-12-09)

Operator reports no mechanical load attached to the DB42S03. First rotation is scoped to Hall-based six-step bring-up, not rated-speed regulation or speed-loop tuning. No load does not establish a safe stall current, inverter shutdown response or maximum speed. Do not assume qualification from this report.

The sole definition of M55_ENABLE_MOTOR_OUTPUT is in this target's CMakeLists.txt, currently 0. Both main.cpp and stm32_tim1_pwm_adapter.cpp consume it and reject a missing definition; neither defines a default. START explicitly reports OUTPUT BUILD DISABLED when compiled with this flag off; STATUS reports OUTPUT_BUILD_ENABLED. This is separate from the existing runtime qualification gate. No new active PWM path, operating setpoint, protection bypass or physical authorization is introduced.

Existing candidate hardware execution remains in Stm32Tim1PwmAdapter::apply(). A motor-running image is not complete: actual current protection, validated idle/BREAK response, run-time/feedback timeouts and qualified operating setpoints remain unresolved. The current raw ADC observer is not synchronized or calibrated for protection. The independent speed/current PI cascade is not required for initial fixed-duty Hall bring-up but existing current-protection requirements remain. Host tests use fake PWM only. No target build/flash performed by this change.

## Consolidated feedback validation (2026-12-09)

Raw current frames now carry a PWM synchronization provenance bit, false for the existing ADC observer. The calculation cascade rejects unsynchronized samples. Raw validity and sample age are exposed in appended debugger fields, and STATUS reports ADC_RAW_VALID and ADC_FRAMES. An expired or failed observation cannot be reported as live. The 10 ms observation window is diagnostic only, not a protection threshold. No new physical execution or calibration is claimed.

## Startup and independent ADC diagnostics (2026-12-09)

Shared startup now executes retained preinit/init arrays after FPU and RAM initialization. This initializes global HallDecoder before main. ADC observation is independent of motor-output initialization in the output-disabled build; it still checks its own setup and clock. The BREAK latch is preserved. New debugger fields are appended, not inserted: tim1_init_failure_mask (bits 0 clock selection, 1 clock readback, 2 timer readback, 3 BREAK GPIO route, 4 latched BREAK, 5 phase GPIO route), bkin_pa6_level (instantaneous GPIO input, not a verified comparator route), hall_mapping_valid and adc_init_attempted. ADC diagnostics remain raw and asynchronous; no physical release.

The debugger message "Not implemented stop reason (assuming exception): undefined" is not a Cortex-M fault status. Inspect ICSR.VECTACTIVE, CFSR and HFSR to distinguish an actual exception from debugger stop classification. Local VS Code/Cortex-Debug settings and version are not tracked here. Do not mask exceptions to hide this message.

## Single-shunt diagnostic topology (2026-12-10)

Installed J5/J6=1Sh, JP1/JP2=open, operator reported. Appended debugger fields installed_current_sense_topology=2 (SingleShunt), current_feedback_qualified=0. Existing ADC rank values are raw voltages only; legacy U/V/W labels do not establish three phase currents. The host-only scalar observation helper rejects unqualified routes, calibration, timing and unsynchronized frames. No physical ADC trigger, rank assignment or reconstruction is qualified. Output remains disabled. See root README for macOS debug recovery.

## Consolidated ADC/BREAK diagnostics (2026-12-10)

ST schematic v3 sheets 1–3 reviewed: J5/J6 1Sh route SENS1/SENS3 to Vshunt_2; R44 is the common shunt, Curr_fdbk2 is the candidate scalar route via R48/PC1. Actual gain, offset, installed routing and valid sampling window remain unqualified. Existing raw ADC sequence unchanged. ADC statistics record count, per-rank min/max and max observed frame interval; timestamps are nominal DWT time and debugger halts distort timing. No PWM synchronization claim. Startup trace captures AF1 after reset/configuration and SR/PA6 around BKE/CEN writes; read-only instrumentation does not change BREAK routing or clear faults. RM0440 AF1.BKINE is bit 0; existing AF1=0 warrants review, not a confirmed physical root cause. No output activation.

Verification: build host tests and existing output-disabled ADC-ON target; after approved diagnostic download with motor supply disconnected, let run freely and pause once. Print motor_run_test_observation. Expect ADC stats count positive, min<=max, trace valid=1, output=0, feedback qualified=0. Report entire structure; do not demand BIF clear. No current calibration or energized test authorized.

## External BREAK route correction (2026-12-10)

Operator trace: AF1 reset=1, configured=0, SR before BKE=0, after BKE=0, after CEN=128 (BIF), PA6 high at both sampled checkpoints. ST AN4277 explains the active-low BREAK risk when the external alternate-function input is inactive. Restore AF1.BKINE=1, retain active-low BDTR configuration, check AF1 readback and treat configuration loss as a hardware-trip condition. AF2 configuration unchanged. No post-enable fault clearing, no BREAK bypass. In output-disabled diagnostics the six phase GPIO pins stay in analog mode rather than switching to timer alternate function when initialization passes. Analog mode is not proof of external driver idle voltage.

Verification: same USB-only output-disabled build and one observation snapshot. Expect AF1 reset/configured/live=1, phase_gpio_analog_mode=1, motor_output_enabled=0, runtime_gate_armed=0, current_feedback_qualified=0. If BIF is absent, initialization may pass; this is only register-level diagnostic evidence, not proof of trip route/threshold/delay. If BIF remains, retain the latch and investigate. Raw ADC acquisition unchanged and asynchronous; user reports 56,715 frames, min 2158/2/2145, max 2165/7/2152, max interval 939 us, timing_invalid=0. No calibration or physical output authorization.

## Output-disabled timer-triggered ADC burst (2026-12-10)

With existing ADC observation enabled and TIM1 initialization successful, startup runs one bounded 1024-sample PC1 ADC1 channel 7 diagnostic burst, TIM1 update TRGO (nominal 20 kHz), rising ADC external trigger, 47.5 ADC sampling cycles at nominal 8 MHz. Sources: ST stm32g474xx.h and stm32g4xx_ll_adc.h (CMSIS/LL). Phase GPIOs must be analog, MOE/AOE clear, active-low BREAK enabled and no BIF. No PWM output, no current calibration or qualified sampling window. CPU read timestamps should cluster around 800 cycles, screening band 400..1200 cycles; 3200-cycle missing-event deadline and finite polling bound. Burst stops ADC, restores original TIM1 CR2 and ADC configuration, then resumes asynchronous three-rank observer. Restore failure latches ADC failure. Debugger halts can invalidate burst, so let startup run without stepping. Status: 0 not attempted, 1 complete, 2 prerequisite/BREAK, 3 register readback, 4 timeout, 5 overrun, 6 sequence/interval error, 7 restore failure. Expected status=1/restored=1/count=1024/interval_errors=0, CFGR=0x520, CR2=0x2A20, raw observer resumes, output=0, feedback_qualified=0. Near-zero idle codes are permitted as raw observations only; never use mean as calibration or infer current. Actual energized sampling, scale/offset, trip response and protection review remain unqualified. Run host tests including idle_adc_burst_tests and one complete observation snapshot after approved diagnostic download with motor supply disconnected.
