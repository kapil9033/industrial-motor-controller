# STM32G474RE M8 Hall diagnostics target

This is a separate target; the V0.2 diagnostics ELF remains unchanged.
USART2 retains the 115200 8-N-1 heartbeat on PA2 and the LED heartbeat on PA5.
There is no PWM, commutation, or gate-driver setup.

`M8_ENABLE_HALL_GPIO` defaults to `OFF`. The default image does not initialize
or read PA15/PB3/PB10. The optional code path initializes those inputs only
when the option is explicitly enabled; do not enable it until electrical
approval. No Hall measurements or rotation are authorized by this target.

The DB42S03 profile uses the user-observed hand-rotation order
`6 -> 2 -> 3 -> 1 -> 5 -> 4` in
`motor_control/profiles/db42s03_hall_profile.hpp`. This sequence is evidence
from the user's test, not manufacturer data. Its `forward` label means only
the recorded test order; it does not imply clockwise or counterclockwise
rotation. Reverse is the opposite order.

When Hall GPIO is enabled, USART2 reports each changed raw state and the
decoder result, for example:

```text
HALL H1=0 H2=1 H3=1 code=6 valid=1 transition_count=0 direction=unknown errors=0
HALL H1=0 H2=1 H3=0 code=2 valid=1 transition_count=1 direction=forward errors=0
```

`transition_count` counts legal adjacent state changes in either direction.
Invalid states (`000` / `111`) and skipped transitions increment `errors`.
PWM, commutation, and gate-driver controls remain unconfigured.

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
source ~/.zshrc
arm-none-eabi-g++ --version

cmake -S firmware/target/stm32g474re/hall_diagnostics \
  -B build/stm32g474re-m9-hall-on-15.2 \
  -DM8_ENABLE_HALL_GPIO=ON
cmake --build build/stm32g474re-m9-hall-on-15.2 --parallel
arm-none-eabi-size build/stm32g474re-m9-hall-on-15.2/stm32g474re_hall_diagnostics.elf
```

Both images are build-only. The OFF image keeps Hall GPIO inactive. The ON
image must not be flashed or used to sample a motor until electrical approval
and a separate flash approval are given.

## Prepared commands — do not run without separate approval

Flash command for the Hall-enabled ELF — **prepared only; do not run without
separate flash approval**:

```sh
openocd -f interface/stlink.cfg -f target/stm32g4x.cfg \
  -c "program build/stm32g474re-m9-hall-on-15.2/stm32g474re_hall_diagnostics.elf verify reset exit"
```

Example serial command for the currently enumerated macOS device; reconfirm
the device name before use:

```sh
screen /dev/cu.usbmodem112403 115200
```

After separate flash approval, capture the USART2 output at 115200 baud while
slowly rotating the unpowered motor by hand. Compare the observed order with
the configured profile; do not treat logical forward/reverse as mechanical
clockwise/counterclockwise. Keep Jesverty disconnected and G1 HOLD.
