# Firmware platform — SYS-02 / SYS-06

`motor_control/` contains portable host-tested control code. `application/` contains the drive state machine and fault manager. `include/platform_interfaces.hpp` declares hardware interfaces.

**There is no bootable MCU firmware here yet.** STM32 startup files, linker scripts, clocks, peripheral drivers and BSP are board-specific and must be generated/reviewed separately. Do not use host `motor_demo` to control physical hardware.

## NUCLEO-G474RE LED blink test

`firmware/blink_test/` is a bare-metal PA5/LD2 LED test with no motor or
power-stage access. Build it separately so it cannot enter the host-only build:

```sh
cmake -S firmware/blink_test -B build/nucleo-g474re-blink
cmake --build build/nucleo-g474re-blink --parallel
```

Flash and verify with OpenOCD:

```sh
openocd -f board/st_nucleo_g4.cfg \
  -c "program build/nucleo-g474re-blink/nucleo_g474re_blink.elf verify reset exit"
```

The blink test also outputs verification messages over the NUCLEO ST-Link
virtual COM port. Connect a serial monitor at **115200 baud, 8-N-1**.
USART2 uses PA2 as TX; no RX connection is required.

## TODO
- [ ] Choose STM32G474 target and review schematic/pin mapping.
- [ ] Create STM32CubeMX project in `firmware/target/stm32g474/` (keep generated licenses).
- [ ] Implement independent PWM disable and gate-fault handling.
- [ ] Map ADC shunts, encoder/Hall and bus voltage with calibration.
- [ ] Measure WCET and validate high priority control ISR before energizing.
- [ ] Add nonvolatile parameters, watchdog, trace and signed update plan.
