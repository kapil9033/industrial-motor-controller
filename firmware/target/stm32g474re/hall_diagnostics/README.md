# STM32G474RE M8 Hall diagnostics target

This is a separate target; the V0.2 diagnostics ELF remains unchanged.
USART2 retains the 115200 8-N-1 heartbeat on PA2 and the LED heartbeat on PA5.
There is no PWM, commutation, or gate-driver setup.

`M8_ENABLE_HALL_GPIO` defaults to `OFF`. The default image does not initialize
or read PA15/PB3/PB10. The optional code path is gated until electrical
approval; do not build it enabled or flash any image before that approval.
No Hall measurements or rotation are authorized by this target.

The source contains an all-zero, invalid Hall sequence sentinel, not a
motor-specific example. Once electrical approval is granted and actual Hall
states are recorded, a verified direction sequence can be configured. Until
then, the enabled path is designed to report raw H1/H2/H3 bits without
claiming a decoded direction. The decoder and bounded telemetry queue are
linked for the future configured mapping.

## Build

Use the complete Arm GNU Toolchain **15.2.Rel1**, not a `--without-headers`
Homebrew compiler. Put its `bin` directory first on `PATH`:

```sh
export PATH=/path/to/arm-gnu-toolchain-15.2.Rel1/bin:$PATH
cmake -S firmware/target/stm32g474re/hall_diagnostics \
  -B build/stm32g474re-hall-diagnostics \
  -DM8_ENABLE_HALL_GPIO=OFF
cmake --build build/stm32g474re-hall-diagnostics --parallel
arm-none-eabi-size build/stm32g474re-hall-diagnostics/stm32g474re_hall_diagnostics.elf
```

The default image is build-only and leaves Hall GPIO inactive. Review the map
and symbols before any separately approved future use.

## Prepared commands — do not run without separate approval

Flash command for the default ELF:

```sh
openocd -f interface/stlink.cfg -f target/stm32g4x.cfg \
  -c "program build/stm32g474re-hall-diagnostics/stm32g474re_hall_diagnostics.elf verify reset exit"
```

Example serial command for the currently enumerated macOS device; reconfirm
the device name before use:

```sh
screen /dev/cu.usbmodem112403 115200
```

Do not flash the Hall-enabled build until electrical compatibility and the
test procedure are approved. Keep Jesverty disconnected and G1 HOLD.
