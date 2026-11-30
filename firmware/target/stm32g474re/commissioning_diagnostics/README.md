# Commissioning diagnostics — M1 partial target

Build only. G1 HOLD. This target does not replace Hall diagnostics and cannot command motion. Volatile commissioning_observation exposes disabled TIM1 register readback, Hall decoder fault observation, ADC12 clock status (ADC sample validity always false) and immutable-by-code zero physical authorization. No actual ADC or PWM setup. Hall input adapter reused from previously reviewed diagnostics. No guaranteed sampling rate or physical shutdown. No target execution authorized.

```sh
cmake -S firmware/target/stm32g474re/commissioning_diagnostics -B build/m1-commissioning
cmake --build build/m1-commissioning --parallel
arm-none-eabi-size build/m1-commissioning/stm32g474re_commissioning_diagnostics.elf
arm-none-eabi-nm -u build/m1-commissioning/stm32g474re_commissioning_diagnostics.elf
arm-none-eabi-objdump -d build/m1-commissioning/stm32g474re_commissioning_diagnostics.elf > build/m1-commissioning/disassembly.txt
```

Upload disassembly and map for review. No flashing. See docs/m1_m3_commissioning.md.
