# Bench control configuration

The portable controller in firmware/application/include/application/bench_control.hpp exposes BENCH_TEST_MODE and Config (duty permille, absolute current mA, ramp permille per distinct update tick, sample age ticks). Defaults are intentionally unconfigured. The flag selects demand planning, not authorization. Faults latch first cause; stop removes planned demand immediately; there is no automatic reset. Equal ticks cannot advance the ramp twice. Caller must supply a monotonic tick and current sample. No physical timing or calibration is implied.

This branch does not connect to PWM, ADC, GPIO, or the existing motor-run gate. Existing target images unchanged. User reports manual bench verification, but no measured protection evidence or G1 release is recorded. Host fixture values are synthetic, not recommended motor settings.

Build the targeted host test from repository root:
```sh
cmake -S . -B build/bench-control -DBUILD_TESTING=ON
cmake --build build/bench-control --target bench_control_tests
ctest --test-dir build/bench-control -R '^bench_control_tests$' --output-on-failure
```
Tests added, not run in connector environment. No flashable motor-rotation firmware supplied.
