# STM32G474RE Hall C++ integration build

This is a **separate, build-only ELF** that links the portable Hall decoder
and bounded telemetry queue with the STM32 C++ runtime. It does not configure
GPIO, Hall inputs, timers, PWM, gate drivers, ADCs, or UART. Do not flash it.
The existing V0.2 diagnostics ELF is unchanged.

The integration `main` uses an intentionally invalid all-zero Hall mapping,
which fails closed; it is not a measured motor sequence. A global decoder
exercises C++ static initialization through `__libc_init_array`. The startup
code copies `.data`, zeros `.bss`, and runs initialization arrays before
calling `main`.

Build with a complete Arm GNU Toolchain installation (not the Homebrew
`--without-headers` compiler). Put its `bin` directory on `PATH` first:

```sh
export PATH=/path/to/arm-gnu-toolchain/bin:$PATH
cmake -S firmware/target/stm32g474re/hall_integration \
  -B build/stm32g474re-hall-integration
cmake --build build/stm32g474re-hall-integration --parallel
```

The build produces `stm32g474re_hall_integration.elf`, `.bin`, and a linker
map. It links the selected target C/C++ runtime so compiler-emitted `memset`
and static initialization dependencies resolve; it does not use host headers.
The target flags disable exceptions, RTTI, thread-safe local statics, and
unwind tables. Inspect the map, `arm-none-eabi-size`, and `arm-none-eabi-nm`
before any future integration decision.

The build result is not evidence that the hardware interface is electrically
safe. Hall GPIO remains inactive and G1 remains HOLD.
