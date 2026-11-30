# Phase 23C — Rebuilt ARM static binary audit

2026-11-30. Reviewed supplied archive phase23-evidence-qnfrao55.zip. ZIP CRC check passed. Manifest source fdc1f3408b0707e41b9e60739e81a031c11169cd, STM32Cube GNU 14.3.1, binutils 2.44.0.20250616. Independently computed SHA256 on both archived ELF bytes:

- Protection: 701f0dade04e4803a58f22e1f61ca99e1baa93086227ec6609813958daebcae0 (660/0/0 text/data/bss).
- Six-step: 7fd401ddcd4b5cf9292a5e62e8b423cebd75ed23743b96ba464dae3644545067 (1412/0/0).

Both match manifest and historical Phase 15B.2 reported hashes. Independently inspected ELF headers, symbols and vector hex using readelf; no named undefined symbols. Both ELF32 little-endian ARM executable, EABI5 hard float, entry 0x08000209, vector at 0x08000000 length 0x208, initial SP 0x20020000. Default exception target 0x0800024d; all 114 external IRQ entries zero. Maps show 512 KiB flash and 128 KiB RAM; no simulation linkage. Reviewed supplied disassembly: reset skips empty data/bss, calls main; default handler loops. Both main paths RCC bit11 reset/clock and five zero TIM1 stores at same addresses/instruction positions as Phase 15B.2. Protection idles; six-step constructs local drive, disables and idles, no retained activation routine. No additional peripheral writes found. Runtime stack not qualified. The identical ELF hashes explain unchanged executable behavior despite host/control source changes; not independent reproducibility across environments or proof of source provenance beyond supplied manifest.

Disposition STATIC_BINARY_REVIEW_PASS for these two non-actuating artifacts. Physical G1/Phase 18 HOLD; no real hardware disable, watchdog, safe reset or fault response established. No target execution or flashing.
