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
