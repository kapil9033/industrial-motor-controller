# M55 staged motor-control test target

**Current status (2026-12-16):** B1–B3 experimental functionality operator-reported complete; B4 current feedback/protection next. See [PROJECT_CONTEXT.md](../../../../PROJECT_CONTEXT.md). The bench image waives qualification flags; G1 hardware qualification remains open. No new powered test is authorized by these instructions. Older dated notes below describe their original diagnostic-only revisions, not the current bench image.

## Bench run image (one flash, settings over UART)

The default image is output-disabled: `START` answers `START BLOCKED: OUTPUT BUILD DISABLED`
and no PWM pin is ever driven. To spin a motor on the bench, build the **bench run image**
once with `-DM55_ENABLE_MOTOR_OUTPUT=ON`. Everything else (mode, direction, duty, run time,
...) is then set **at run time over the UART**, so you do not rebuild to change it.

> **Safety.** The bench image waives the staged qualification gates (independent inhibit,
> ADC calibration, hardware overcurrent trip, bus monitor, mechanical guard, current loop):
> they are **not verified** here. Use it only on a bench with an unloaded, guarded motor,
> a current-limited supply, and a hand on the supply switch. Duty is not a current limit.
> What stays active is listed under [Protections](#protections-in-the-bench-image).

### Build and flash

```sh
cmake -S firmware/target/stm32g474re/motor_run_test \
  -B build/stm32g474re-motor-run-bench \
  -DM55_ENABLE_HALL_GPIO=ON \
  -DM55_TIM1_DEADTIME_DTG=32 \
  -DM55_ENABLE_MOTOR_OUTPUT=ON
cmake --build build/stm32g474re-motor-run-bench --parallel
```

Flash with the OpenOCD command in [Flash command](#flash-command--approval-required) below,
using the bench build directory (it requires your explicit approval to energize hardware). Open USART2 at 115200 8-N-1 (the ST-LINK virtual COM port) and send
uppercase lines ending in CR and/or LF.

### Build-time flags (CMake)

| Flag | Default | Meaning |
|---|---|---|
| `M55_ENABLE_MOTOR_OUTPUT` | `OFF` | Master switch. `OFF`: output-disabled diagnostics image. `ON`: `START` may drive TIM1 PWM. Single definition, in `CMakeLists.txt`. |
| `M55_BENCH_MAX_DUTY_PERCENT` | `20` | **Hard ceiling** on duty, 1..20 %. Enforced again inside the PWM adapter, so no runtime value can exceed it. Build-time only. |
| `M55_ENABLE_HALL_GPIO` | `ON` | Hall inputs PA15/PB3/PB10. **Must be ON** in an output build (compile error otherwise). |
| `M55_TIM1_DEADTIME_DTG` | `32` | TIM1 dead time, linear DTG 0..127. 32 is 2.0 us at HSI16. See the dead-time note under "Notes from bring-up" below. |
| `M55_ENABLE_ADC_OBSERVATION` | `OFF` | Raw ADC burst diagnostics. Only used by the **output-disabled** image. The bench image initializes the ADC itself for the sweep snapshots. |
| `M55_BENCH_DUTY_PERCENT` | `5` | **Boot default** duty, 1..`M55_BENCH_MAX_DUTY_PERCENT`. Runtime: `SET DUTY`. |
| `M55_BENCH_MAX_RUN_MS` | `5000` | **Boot default** automatic stop after START, 100..60000 ms. Runtime: `SET RUNMS`. |
| `M55_BENCH_HALL_STALE_MS` | `1000` | **Boot default** stall/lost-Hall stop, 50..5000 ms. Runtime: `SET STALEMS`. |
| `M55_BENCH_SWEEP` | `OFF` | **Boot default** mode: `ON` boots in `SWEEP` (or `HOLDn`, see next flag) instead of `RUN`. Runtime: `SET MODE`. |
| `M55_BENCH_SWEEP_ONLY_STEP` | `-1` | With `M55_BENCH_SWEEP=ON`: `-1` sweeps all patterns, `0..5` boots in `HOLDn`. Runtime: `SET MODE HOLDn`. |
| `M55_BENCH_SWEEP_STEP_MS` | `300` | **Boot default** sweep/hold step time, 50..5000 ms. Runtime: `SET STEPMS`. |
| `M55_BENCH_REVERSE` | `OFF` | **Boot default** direction (`ON` = reversed). Runtime: `SET DIR`. |

Out-of-range values stop the build (`static_assert`). Settings made over the UART live in RAM
only: a reset returns to the boot defaults above (`DEFAULTS` does the same without a reset).
Boot defaults are configurable, but accepted parser/build ranges are not qualified operating limits. Do not expand the previously reported test envelope without review.

### UART commands

| Line | Effect |
|---|---|
| `START` | Runs the current settings (see modes below). |
| `STOP` | Disables all outputs immediately and cancels a sweep. |
| `STATUS` | `OUTPUT_BUILD_ENABLED`, `ARMED`, `FAULT`, `FAULT_MASK`, `BIF`, `HALL_ERR`, `HALL`, `MOE`, `INIT_FAIL_MASK`, ... |
| `CONFIG` | Prints the current settings (`CFG_MODE`, `CFG_DIR`, `CFG_DUTY_PCT`, `CFG_DUTY_MAX_PCT`, `CFG_RUNMS`, `CFG_STALEMS`, `CFG_STEPMS`). |
| `DEFAULTS` | Restores the boot defaults. |
| `SET MODE RUN` | Hall-commutated run. |
| `SET MODE SWEEP` | Open-loop: all six patterns twice (12 steps), Hall only reported. |
| `SET MODE HOLDn` | Open-loop: holds pattern `n` (0..5) for 6 steps, for meter/scope probing. |
| `SET DIR FWD` / `SET DIR REV` | Commutation direction. `REV` is the forward table with high and low sides swapped (`forward[(i+3)%6]`). |
| `SET DUTY n` | Duty in percent, 1..`CFG_DUTY_MAX_PCT`. |
| `SET RUNMS n` | Automatic stop after `n` ms, 100..60000. |
| `SET STALEMS n` | Stall stop after `n` ms without a Hall edge, 50..5000. |
| `SET STEPMS n` | Sweep/hold step time, 50..5000 ms. |

Replies: `OK`, `OK DEFAULTS`, `ERR VALUE` (unknown key, bad number, out of range; nothing
changed), `ERR BUSY: STOP FIRST` (settings cannot change while the motor is driven;
`CONFIG` still works), `ERR COMMAND` (unknown line; also disables outputs).
Lines must be exact: uppercase, single spaces, no trailing text.

### Typical sessions

First bring-up of a new board or motor (low supply voltage, motor unloaded):

```
CONFIG
SET DUTY 15
SET MODE HOLD0        # hold one pattern ~6 s; measure the motor terminals or probe the pins
START
SET MODE SWEEP        # 12 open-loop steps: does the Hall code follow the field?
START
SET MODE RUN          # the real Hall-commutated run
START
```

Compare directions at the same voltage and duty, from rest each time:

```
SET MODE RUN
SET DIR FWD
START                 # note direction= and RUN_RPM_ABS
SET DIR REV
START
```

### What the image prints

| Output | Meaning |
|---|---|
| `START ACCEPTED` / `START REJECTED` | Hall run started, or refused. A rejection prints `FAULT_MASK`, `BIF`, `HALL_NOW`, `APPLY_FAIL`, `BDTR`, `TIM1_SR`, `PA6`. |
| `START REJECTED: BAD CONFIG OR FAULT LATCHED` | The table or PWM settings could not be applied, usually because a fault is latched. Reset the board. |
| `RUN_RPM_ABS=n` | Hall-based speed estimate, every 500 ms while running. Unqualified. |
| `HALL H1=.. code=.. transition_count=.. direction=..` | Hall decoder telemetry. While running, at most one report per 200 ms. `direction=forward` follows the profile's Hall order 6,2,3,1,5,4. |
| `RUN TIME LIMIT: STOPPED` | `SET RUNMS` expired. Normal end of a run. |
| `FAULT HALL STALE: STOPPED` | No Hall edge for `SET STALEMS` ms. Latches `FeedbackStale`; reset the board to clear. |
| `SWEEP STARTED`, `SWEEP_PATTERN_FOR_HALL=h`, `HALL_AFTER=h`, `SWEEP DONE: OUTPUT OFF` | Open-loop step log: which Hall state's pattern was applied, and the Hall code read at the end of the step. |
| `ADC_IDLE_CH1_PA0`, `ADC_IDLE_CH7_PC1`, `ADC_IDLE_CH6_PC0`, then `ADC_RUN_*` | Mean of 32 raw 12-bit readings of the three candidate shunt inputs, once before outputs turn on and once per step. A clear shift means current flows. Offsets and gains are **not** qualified. `ADC_OK=0` means the snapshot failed. |
| `PAD_HIGH_OF_2000_<pin>` | How many of 2000 reads of the pin were high: the real pad duty. HIN pins `PA8/PA9/PA10`, LIN pins `PA7/PB0/PB1`. HIN is active high, LIN is active low. A floating phase reads HIN 0 and LIN 2000. |
| `TIM1_CCER`, `TIM1_BDTR`, `TIM1_CCR1..3` | Timer registers after the pattern was applied. |
| `ERR UART RX` + `UART_ISR` | Receive error. ISR bits: 1 parity, 2 framing, 4 noise, 8 overrun. Outputs are disabled. |

Fault and init codes:

| Value | Bits / codes |
|---|---|
| `FAULT_MASK` | 4 Hall invalid or illegal transition, 16 BREAK / hardware trip, 32 output failure, 64 Hall stale |
| `INIT_FAIL_MASK` | bit 0 clock select, 1 clock readback, 2 timer readback, 3 BREAK GPIO route, 4 latched BREAK/BIF, 5 phase GPIO route. Non-zero blocks `START` (`NOT QUALIFIED`). |
| `APPLY_FAIL` | 1 not initialized, 2 PWM frequency, 3 duty above ceiling or zero, 4 BIF set before, 5 invalid phase pattern, 6 pulse width out of range, 7 BIF after update, 8 MOE did not set, 9 BIF after MOE |

### Protections in the bench image

- Operator `START` is the authorization (readiness flags are waived, see the
  "BENCH-ONLY WAIVER" comment in `main.cpp`).
- BKIN/BIF/AF1 are polled every loop; a trip forces all outputs off.
- Duty is limited to `M55_BENCH_MAX_DUTY_PERCENT` by both the console and the PWM adapter.
- Automatic stop after `RUNMS`; stall/lost-Hall stop after `STALEMS` (Hall run only).
- Sweep and hold are bounded (6 or 12 steps) and abort on a BREAK trip.
- `STOP`, any unknown line, or a UART receive error disables the outputs.
- A latched fault (stale Hall, hardware trip, output failure) is cleared only by a board reset.
- Not provided: speed or current regulation, hardware overcurrent trip, ramping, persistent settings.

### Notes from bring-up on the DB42S03 + X-NUCLEO-IHM08M1 bench

- **Supply voltage.** At a 10 V motor supply the low-side MOSFETs did not conduct (all three
  outputs read about 1.4 V and no current flowed) although every pad level was correct. At
  12 V and 14 V the motor ran. The cause is not confirmed; it is consistent with the board's
  gate-drive supply having too little headroom at 10 V, so check the IHM08M1 schematic before
  relying on a lower supply.
- **Dead time and effective duty.** With `M55_TIM1_DEADTIME_DTG=32` (2 us) the high-side pulse is
  the commanded pulse minus the dead time. At 5 % duty (2.5 us) it is about 0.5 us, roughly
  1 %: too little to move the rotor. At 15 % it is 5.5 us, roughly 11 %. The pad sampler
  shows this directly (about 212..224 of 2000 for HIN at 15 %).
- **Floating phase.** A floating phase is driven with HIN low and LIN high (both gate-driver
  inputs inactive). Leaving the timer channel fully disabled made LIN read low, which turns
  the low-side MOSFET on.
- **MOE readback.** The main output enable does not read back as set on the very next read;
  the adapter waits up to 64 reads for it (code 8 only if it never appears).
- **Reverse table.** The profile's own `reverse` table is the forward table shifted by one
  step (`reverse[i] == forward[i-1]`), which still drives the rotor the same way with less
  torque. `SET DIR REV` therefore uses `forward[(i+3)%6]` instead.
- **Direction labels.** On this bench the profile's forward table made the Hall decoder report
  `direction=reverse`. The labels follow the profile's Hall order, not a mechanical
  convention; use `SET DIR` to get the direction you want.
- **Open-loop sweeps** can look erratic (forward, back, small moves): a held or slowly stepped
  pattern is an alignment torque, not a rotation. Use `RUN` for real rotation.
- **Debug output rate.** One printed line per Hall edge floods the UART at speed, so Hall reports
  are throttled to 200 ms while running.

### Where the code lives

| File | Role |
|---|---|
| `main.cpp` | Run loop, START/STOP/STATUS, sweep, monitors, console wiring |
| `bench_console.hpp` | Pure parser and settings for `CONFIG` / `SET ...` / `DEFAULTS` (host-tested by `tests/test_bench_console.cpp`) |
| `stm32_tim1_pwm_adapter.cpp` | TIM1 PWM, duty ceiling, BREAK checks, `apply_failure()` |
| `CMakeLists.txt` | The only definition of the build flags |

## Residual B2/B3 issues and B4 handoff

- Duplicate START can disable/reconfigure and restart the run timer; not idempotent.
- Busy checks prevent settings changes while driving, not while coasting; standstill is not independently verified.
- Unknown commands in sweep do not clear sweep_active; sweep/hold step-count limits are separate from RUNMS. Review lifecycle with fake PWM before further powered testing.
- Normal RUN ADC observation is disabled; current_feedback_qualified is derived from waived readiness and must not be interpreted as measured qualification.
- B4: single-shunt calibration/synchronized acquisition and independent protection evidence; retain existing output-disabled default. Full host/target logs and reverse hardware evidence pending independent review.

## Hall GPIO, UART and heartbeat

Hall GPIO sampling is controlled by `M55_ENABLE_HALL_GPIO`, which defaults to
`ON` to support the previously captured DB42S03 Hall sequence. It configures
PA15/PB3/PB10 as inputs and reports changed states on USART2 at 115200 8-N-1.
The PA5 LED toggles every 0.5 seconds; USART2 reports a one-second
`HEARTBEAT #` count. The UART receive path accepts `START`, `STOP` and `STATUS` (and, in the bench image,
`CONFIG` / `SET ...` / `DEFAULTS`, see above); in the output-disabled image `START` only
reports `OUTPUT BUILD DISABLED`. Disable Hall GPIO with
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
  -DM55_TIM1_DEADTIME_DTG=32 \
  -DM55_ENABLE_MOTOR_OUTPUT=ON \
  -DM55_BENCH_SWEEP=ON \
  -DM55_BENCH_DUTY_PERCENT=15 \
  -DM55_BENCH_SWEEP_STEP_MS=1000 \
  -DM55_BENCH_SWEEP_ONLY_STEP=2
cmake --build build/stm32g474re-motor-run-test-15.2 --parallel


cmake -S firmware/target/stm32g474re/motor_run_test \
  -B build/stm32g474re-motor-run-test-15.2 \
  -DM55_ENABLE_HALL_GPIO=ON \
  -DM55_TIM1_DEADTIME_DTG=32 \
  -DM55_ENABLE_MOTOR_OUTPUT=ON \
  -DM55_BENCH_SWEEP=OFF \
  -DM55_BENCH_DUTY_PERCENT=15 \
  -DM55_BENCH_HALL_STALE_MS=1000 \
  -DM55_BENCH_MAX_RUN_MS=5000
cmake --build build/stm32g474re-motor-run-test-15.2 --parallel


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

The diagnostic build defaults to output disabled; the current branch also contains an experimental output-enabled bench build. No new flash or powered test authorization is implied. A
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
