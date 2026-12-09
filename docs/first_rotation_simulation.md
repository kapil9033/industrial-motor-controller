# First rotation software simulation

This is a host-only integration test, not a motor operating procedure.
The simulation owns a RAM-only implementation of IPwm; the target does not
link this class. Synthetic configuration values are not motor settings.

Flow: UART parser -> FirstRotationSimulation -> MotorRunExecutor ->
SixStepDrive -> SixStepCommutator -> RAM-only PWM sink.

A valid stationary Hall sample establishes initial rotor sector. Each legal
Hall transition updates the stored phase pattern. START requires valid
synthetic feedback; STOP disables output; STATUS refreshes the simulated
command watchdog. Invalid commands, hardware-trip fixtures, stale current,
overcurrent, missing Hall transitions, clock regression and command/run
timeouts latch a fault. A new simulation instance is required after a fault.
No speed PI is required for this scenario. The test does not simulate
mechanical dynamics or demonstrate actual current protection.

Run from repository root:
```sh
cmake -S . -B build/full-validation -DBUILD_TESTING=ON
cmake --build build/full-validation --target first_rotation_simulation_tests
ctest --test-dir build/full-validation -R '^first_rotation_simulation_tests$' --output-on-failure
```

The target's single M55_ENABLE_MOTOR_OUTPUT definition remains 0.
No physical release, firmware flash or hardware change is authorized.
