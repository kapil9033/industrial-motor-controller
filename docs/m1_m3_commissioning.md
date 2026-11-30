# M1–M3 commissioning work package (G1 HOLD)

Existing assembly retained per operator: NUCLEO-G474RE, IHM08M1, DB42S03; no changes to wiring or jumpers, previously reviewed photographs accepted as working baseline, DMM only. Supply must remain disconnected. No repeat photos requested.

## M1 — Target firmware (partial, build-only)
New separate commissioning_diagnostics target links existing Hall GPIO input adapter and portable drive, initializes TIM1 with previously audited disabled-only sequence, reads CR1/CCER/BDTR/AF1/AF2 into volatile observation structure, latches nonzero-register and Hall fault observations. No gate GPIO writes, timer enable, actual PWM, start command, ADC conversions, current scaling or physical output authorization. ADC12 clock observation only (RM0440 RCC_AHB2ENR bit13; https://www.st.com/resource/en/reference_manual/rm0440-stm32g4-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf). No timing guarantee, no hardware inhibit claim, register mismatch is diagnostic not physical shutdown. Existing two targets unchanged. No binary export or flash command for new target. M1 acceptance: compile/link new ELF, no undefined symbols, inspect disassembly and map for allowed writes, confirm disabled-only path and Hall input-only GPIO changes; separate approval before any target execution. Remaining M1 actual ADC acquisition and PWM configuration blocked by electrical qualification and verified channel/polarity data.

## M2 — Hardware qualification
All eight G1 entries remain open; see qualification_register.json and gate_driver_safety_checklist.md. Acceptance requires qualified design review, verified independent shutdown, dynamic reset/fault response and current protection, phase alignment, guarding and approved measurement procedure. DMM alone cannot establish dynamic evidence. No power procedure provided or authorized.

## M3 — Motor commissioning
Acceptance after M2 and actual reviewed target integration: approved first rotation, verified direction, current/velocity monitoring, safe stop, then speed control. No guessed commutation map, duty/current/voltage values or activation-capable build. M3 implementation and execution blocked, not complete.

## Test M1 first
Use known Cube toolchain PATH and build the new isolated target only, see README. Existing collector now includes all three targets if a complete evidence bundle is desired; no repeated host test required for target-only change. Local build/manual review pending. No power, wiring or flash changes.

## M1 local build result

Operator reported successful compile/link of new target at expected checkpoint 18e35f7 via completed checklist, text 2024 B, data 0, bss 48 B. Three nonfatal warnings from C++-specific flags on C adapter. Scoped C++ flags to CXX in CMake; no runtime source changes; corrected build not tested. Checklist reports no undefined symbols and generated disassembly. Original ELF, linker map and disassembly still required for static review; preserve before rebuilding. Reported build PASS is not runtime or electrical qualification. M2/M3 remain blocked.

## M1 static binary review (2026-11-30)

Uploaded m1-evidence.zip directly inspected; all three entries CRC pass. Actual ELF SHA256 2440db874e8e2d0de8ae91da21154747ac2c954bd1bce6476cddd28411b2d287, ELF32 little-endian ARM EABI5 hard float, entry 0x08000209, vector section 0x208 bytes at 0x08000000, initial SP 0x20020000, default exception handler 0x0800024d, 114 zero external IRQ vectors. .text 0x5e0 plus vectors = 2024 bytes, .data zero, .bss 48 bytes at 0x20000000. No named UND in actual ELF. Supplied disassembly reviewed: reset clears bss, calls main; default handler loops. Main resets/enables TIM1 then five zero stores at 0x0800027a–0x0800028a; constructs disabled SixStepDrive, calls Hall input-only initializer (RCC GPIOA/B clocks, masks PA15/PB3/PB10 MODER/PUPDR only), repeatedly reads timer registers and Hall IDR, records ADC12 clock bit and zero ADC validity/physical authorization. Mismatch invokes software disable, not hardware shutdown; no physical output enable, ADC conversions, or PWM alternate function found in supplied disassembly. Hall reads are not simultaneous, no sample timing guarantee; RAM observation not atomic, counter wraps, default handler no shutdown. No embedded source commit or toolchain manifest; association with 18e35f7 is operator-reported, supplied disassembly not independently regenerated. STATIC_BINARY_REVIEW_PASS scoped to partial non-actuating M1. No flash/runtime evidence. CMake flags fix not verified. No repeat builds needed for this artifact. M2 and M3 remain blocked; no energization.

M2 documentary follow-up: see [manufacturer protection review](m2_protection_review.md). Existing protective features confirmed, no G1 entry closed. Manufacturer inquiries drafted but not sent. No additional build or simulation requested.
