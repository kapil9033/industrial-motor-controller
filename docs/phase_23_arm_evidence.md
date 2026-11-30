# Phase 23C — Build-only ARM evidence

Run from repository root with motor supply disconnected; no board connection needed. Select the previously successful STM32Cube candidate GCC 14.3.1 for comparable evidence. Original 15.2.Rel1 reference remains unchanged. Script uses only Git, Python standard library, CMake and ARM compiler/binutils. It checks tracked cleanliness, tool directory consistency, C++ headers, fresh builds, maps and undefined symbols, records source SHA/tool versions/ELF hashes and emits an archive containing both target ELF, maps, disassembly, symbols, sections and vectors (plus build files). No flashing/debugger/device operations. Archive may contain local build paths; review before sharing.

```sh
export PATH="$HOME/Library/Application Support/stm32cube/bundles/gnu-tools-for-stm32/14.3.1+st.2/bin:$PATH"
rehash
python3 scripts/collect_arm_evidence.py
```

Upload generated ZIP (or manifest, both maps, disassemblies, symbols, sections and vectors). Manual audit compares current binaries to phase_15b2_binary_audit.md and source: reset handler and vectors, RCC/TIM1 five zero stores, no unexpected GPIO/PWM/comparator writes or retained activation paths, no host mock linkage, stack limitations. Symbol absence alone is not proof; inspect instructions and memory layout. Do not claim pass from build success. G1 HOLD.
