# Phase 15B.2 — Static ARM binary review

2026-11-30. Build source HEAD reported f316045; STM32Cube GNU Tools 14.3.rel1.20251027-0700 (GCC 14.3.1). Both builds and nm -u pass per user log. Reviewed all four uploaded linker maps and disassembly text files. Original ELF bytes not provided; hashes are user-reported, not independently recomputed.

| Target | Vector size | Text incl. rodata (excluding vector) | Total text per size | data/bss |
|---|---:|---:|---:|---:|
| inverter_protection | 0x208 | 0x8c | 660 B | 0/0 |
| six_step_control | 0x208 | 0x37c | 1412 B | 0/0 |

Both maps locate vectors at 0x08000000, Reset_Handler at 0x08000208, Default_Handler at 0x0800024c, main at 0x08000250, _estack at 0x20020000. Empty data/bss skip RAM initialization loops. Default_Handler loops without shutdown. Vector contents themselves not dumped; stack high-water and electrical behavior not measured.

Both main routines perform RCC 0x40021040 bit 11 set/clear and 0x40021060 bit 11 set, then five zero stores using base literal 0x40012000:

| Register | Address | Protection instruction | Six-step instruction |
|---|---|---|---|
| BDTR | 0x40012c44 | 0x08000272 | 0x08000276 |
| CCER | 0x40012c20 | 0x08000276 | 0x0800027a |
| CR1 | 0x40012c00 | 0x0800027a | 0x0800027e |
| AF1 | 0x40012c60 | 0x0800027e | 0x08000282 |
| AF2 | 0x40012c64 | 0x08000282 | 0x08000286 |

Protection loops at 0x08000286. Six-step constructs local SixStepDrive at 0x08000298, calls disable at 0x0800029e and loops at 0x080002a2. Constructor calls HallDecoder and SixStepCommutator; memcpy copies constant data into stack-owned object. Disable branches to stop then force_all_off, which changes software pattern/duty only. Main saves LR and allocates 140 bytes before nested calls; zero static RAM does not mean zero stack. Map retains these routines and memcpy, discards start, sample_hall, set_pwm, configure and other unused sections. No C backend linked in either target. No additional peripheral writes or activation path identified in reviewed executable instructions. No new GPIO, comparator, timer PWM or break configuration.

Disposition: STATIC_BINARY_REVIEW_PASS for supplied text evidence; no target execution, flash, physical off-state, fault shutdown, independent inhibit or safety certification established. G1 HOLD. STM32Cube 14.3.1 accepted for these reviewed builds only; original Arm 15.2.Rel1 reference baseline not formally replaced.
