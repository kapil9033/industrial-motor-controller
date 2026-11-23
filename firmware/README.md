# Firmware platform — SYS-02 / SYS-06

`motor_control/` contains portable host-tested control code. `application/` contains the drive state machine and fault manager. `include/platform_interfaces.hpp` declares hardware interfaces.

**There is no bootable MCU firmware here yet.** STM32 startup files, linker scripts, clocks, peripheral drivers and BSP are board-specific and must be generated/reviewed separately. Do not use host `motor_demo` to control physical hardware.

## TODO
- [ ] Choose STM32G474 target and review schematic/pin mapping.
- [ ] Create STM32CubeMX project in `firmware/target/stm32g474/` (keep generated licenses).
- [ ] Implement independent PWM disable and gate-fault handling.
- [ ] Map ADC shunts, encoder/Hall and bus voltage with calibration.
- [ ] Measure WCET and validate high priority control ISR before energizing.
- [ ] Add nonvolatile parameters, watchdog, trace and signed update plan.
