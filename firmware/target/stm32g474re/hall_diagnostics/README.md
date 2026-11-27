# STM32G474RE M8 Hall diagnostics target

This is a separate target; the V0.2 diagnostics ELF remains unchanged.
USART2 retains the 115200 8-N-1 heartbeat on PA2 and the LED heartbeat on PA5.
There is no PWM, commutation, or gate-driver setup.

`M8_ENABLE_HALL_GPIO` defaults to `OFF`. The default image does not initialize
or read PA15/PB3/PB10. The optional code path initializes those inputs only
when the option is explicitly enabled; do not enable it until electrical
approval. No Hall measurements or rotation are authorized by this target.

The source contains an all-zero, invalid Hall sequence sentinel, not a
motor-specific example. Once electrical approval is granted and actual Hall
states are recorded, a verified direction sequence can be configured. Until
then, the enabled path reports raw H1/H2/H3 bits over USART2 when the sampled
state changes, marked `map=UNCONFIGURED`; it does not claim a decoded
direction. The decoder and bounded telemetry queue are linked for the future
configured mapping.

## Build

Use the complete Arm GNU Toolchain **15.2.Rel1**, not a `--without-headers`
Homebrew compiler. Put its `bin` directory first on `PATH`:

```sh
export PATH=/path/to/arm-gnu-toolchain-15.2.Rel1/bin:$PATH
cmake -S firmware/target/stm32g474re/hall_diagnostics \
  -B build/stm32g474re-hall-diagnostics-off \
  -DM8_ENABLE_HALL_GPIO=OFF
cmake --build build/stm32g474re-hall-diagnostics-off --parallel
arm-none-eabi-size build/stm32g474re-hall-diagnostics-off/stm32g474re_hall_diagnostics.elf
```

Only after electrical approval, prepare the Hall-enabled ELF in a separate
build directory:

```sh
cmake -S firmware/target/stm32g474re/hall_diagnostics \
  -B build/stm32g474re-hall-diagnostics-on \
  -DM8_ENABLE_HALL_GPIO=ON
cmake --build build/stm32g474re-hall-diagnostics-on --parallel
arm-none-eabi-size build/stm32g474re-hall-diagnostics-on/stm32g474re_hall_diagnostics.elf
```

Both images are build-only. The OFF image keeps Hall GPIO inactive. The ON
image must not be flashed or used to sample a motor until electrical approval
and a separate flash approval are given.

## Prepared commands — do not run without separate approval

Flash command for the Hall-enabled ELF — **prepared only; do not run without
separate flash approval**:

```sh
openocd -f interface/stlink.cfg -f target/stm32g4x.cfg \
  -c "program build/stm32g474re-hall-diagnostics-on/stm32g474re_hall_diagnostics.elf verify reset exit"
```

Example serial command for the currently enumerated macOS device; reconfirm
the device name before use:

```sh
screen /dev/cu.usbmodem112403 115200
```

Do not flash the Hall-enabled build until electrical compatibility and the
test procedure are approved. Keep Jesverty disconnected and G1 HOLD.
