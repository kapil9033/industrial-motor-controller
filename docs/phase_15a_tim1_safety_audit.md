# Phase 15A — TIM1 startup and gate safety source audit

Date: 2026-11-30. Reviewed source baseline: e17c262833b2697e1f742e12bb515894ddee824f.
Disposition: **SOURCE_AUDIT_COMPLETE / G1 HOLD / electrical safety NOT VERIFIED**.
Scope: read-only firmware review; this report and project checkpoint are the only changes.
No target build, flash, debugger access, bench activity or register configuration was performed.
The manufacturer facts below are attributed to existing repository reviews, not a new inspection of manufacturer PDFs.

## 1. Target inventory and startup sequence

Paths below are relative to firmware/target/stm32g474re/ unless specified.

| Target | Actual source behavior | Implication |
|---|---|---|
| inverter_protection | CMakeLists.txt links diagnostics/startup_stm32g474xx.s and main.c. main resets TIM1, enables its bus clock, clears five registers, then loops. | Disable-only build, no GPIO control. |
| six_step_control | CMakeLists.txt links the same startup plus main.cpp and portable C++ motor/drive modules. main calls tim1_force_disabled(), constructs SixStepDrive with observed Hall sequence, calls drive.disable(), then loops. | No PWM, Hall GPIO, enable path or phase alignment table in this target. |
| diagnostics | main.c gpio_init configures PA5 LED and PA2 UART TX AF7; uart_init configures USART2; heartbeat loop. | No TIM1/gate-pin configuration. |
| hall_diagnostics | CMakeLists.txt uses hall_integration/startup_hall_integration.s and diagnostics/hall_gpio_adapter.c. main.cpp:103–136 configures LED/UART, :164–194 optionally initializes Hall GPIO and loops. M8_ENABLE_HALL_GPIO defaults OFF. | No TIM1 or gate AF; Hall-on is separate diagnostic feature. |
| hall_integration | main.cpp: decoder and telemetry queue with no hardware mapping, processes raw 0 and loops. | No timer or motor outputs. |
| stm32_motor_backend.c | All callbacks return UNSUPPORTED or INVALID_REQUEST; no MMIO. Root CMake host target only, not linked by the reviewed inverter/six-step target CMake files. | Phase 14C host verification is not target verification. |

Shared diagnostics/startup_stm32g474xx.s, Reset_Handler: copies .data, zeros .bss, calls main, loops if main returns. It does not force any gate state before main. Default_Handler loops without shutdown; external IRQ vector space is zero-filled, not a fault-handling implementation. hall_integration/startup_hall_integration.s additionally calls __libc_init_array before main and likewise has a looping Default_Handler. No reset/fault-safe electrical behavior follows from this code. In particular, a debugger halt or exception can prevent the disable code being reached.

## 2. Register audit

Source: inverter_protection/main.c (main), six_step_control/main.cpp (tim1_force_disabled). Both execute the same sequence: assert RCC_APB2RSTR TIM1 bit, read back, release reset, enable RCC_APB2ENR TIM1 clock, read back, then write BDTR, CCER, CR1, AF1, AF2 to zero in that order. This is source-level evidence only, not runtime readback. The reset-to-main interval remains uncontrolled by this routine.

| Register / field | Explicit source write | Finding |
|---|---|---|
| RCC APB2 reset / enable | TIM1 bit 11 reset pulse, clock enabled | Clock left on; no proof of actual register state. |
| CR1 | 0 | CEN clear; no counter start. |
| CCER | 0 | Channel enables and complementary enables clear; polarity bits zero, not an approved L6398 polarity configuration. |
| BDTR | 0 | MOE/AOE and BKE/BK2E clear; OSSI/OSSR and DTG zero. No configured protection or validated dead time. |
| AF1 / AF2 | 0 | Internal break source selection not enabled. |
| CR2 / OISx/OISxN | No explicit write | Reset-dependent, no approved idle-state policy. |
| CCMR1/2/3 | No explicit write | Reset-dependent; no PWM mode selected. |
| CCR1/2/3 (and other CCRs) | No explicit write | Reset-dependent; no duty programmed. |
| ARR / PSC / RCR / CNT | No explicit write | Reset-dependent; no period, prescaler or counter value established by this code. |
| EGR / SR / DIER / SMCR | No explicit write | No update, fault IRQ, DMA or trigger configuration in these routines. |

No numeric reset values are claimed for registers not written. Confirm the applicable RM0440 revision and actual target disassembly/readback in a separately approved verification task. Earlier reports of configured PWM channels, MOE set or active counter at startup are not supported by these two sources.

## 3. GPIO, polarity and board evidence

Source: hardware/prototypes/v0_1/firmware_pin_mapping.md, gate_driver_safety_checklist.md, references.md and inverter_protection/README.md. The six_step_control main.cpp kReviewedRoutes table is compile-time metadata only, not GPIO programming; it stores pin numbers without port identifiers, so it is not sufficient as a reusable pin configuration.

| Phase | HIN (documented candidate) | LIN (documented candidate) |
|---|---|---|
| U | PA8 CH1 AF6, CN10-23 | PA7 CH1N AF6, CN10-15 |
| V | PA9 CH2 AF6, CN10-21 | PB0 CH2N AF6, CN7-34 |
| W | PA10 CH3 AF6, CN10-33 | PB1 CH3N AF6, CN10-24 |

No gate GPIO mode, AF, latch, pull or output type is set by the two TIM1 disable-only targets. Diagnostics touches PA5/PA2 only; optional Hall adapter touches PA15/PB3/PB10 as inputs without pulls, and reads IDR. It does not establish Hall voltage compliance, particularly PB10. No phase output activation is present.

Repository manufacturer review describes L6398 HIN active high and LIN active low; logical all-off is HIN low/LIN high. Both low is not all-off. Timer channel disable, GPIO reset, complementary waveform semantics and absence of PWM do not establish this driver-side state. Prior USB-only connector measurements near zero on LIN cannot demonstrate all-off with driver powered. Actual installed bias network, driver supply, gate-source levels and transients remain unverified. Board schematic version 3 applicability to reported MB1191-C01 Rev C and fitted links remain open. PB15 alternative is not approved.

## 4. Fault and reset gaps

- CPOUT is documented as active-low overcurrent indication; candidate CN10-12/PA12 TIM1_ETR route is not a verified BREAK input. PA6/BKIN and PA11/BKIN2 are candidate routes only; internal COMP3 possibility remains unverified. Do not select any of these in this phase.
- Both TIM1 disable routines explicitly clear break enables and internal routing; no comparator or interrupt setup. They are non-actuating diagnostics, not a working protection implementation.
- No independent hardware gate inhibit is established on the stock board. The prior interposer/latch is a proposal only. Software state, timer BREAK and bench supply limiting cannot substitute for independent protection.
- Reset/boot, arbitrary halt, HardFault, watchdog, brownout, MCU power loss, driver power loss, partial supply and recovery behavior at actual driver pins and MOSFET gates are all UNKNOWN.
- No verified dead-time requirement, phase alignment, current trip threshold or latency evidence exists. No numerical settings are selected.

## 5. Disposition and next phase

| Item | Status |
|---|---|
| Source target and startup paths reviewed | DONE |
| Explicit register writes and absent configuration classified | DONE |
| Documented routes and polarity distinguished from implemented configuration | DONE |
| Physical reset/off state and actual installed routing | UNKNOWN / BLOCKER |
| Independent inhibit and overcurrent trip/latch | NOT VERIFIED / BLOCKER |
| Target ELF/disassembly for current commit | NOT RUN |
| Phase 15B physical safe-output implementation | HOLD pending reviewed hardware evidence |

Recommended next task: Phase 15B.0, software-only safe-output contract and build-only verification planning. Do not configure gate pins or timer AF, enable PWM, or add hardware actuation. Record ownership, fail-closed result semantics, required evidence for a future target implementation, and test coverage using mocks or pure logic only. A separate qualified review must approve the actual electrical design and test procedure before any register-level gate initialization or bench activity. Keep Jesverty disconnected; no flash. Preserve the existing M9 image. The C/C++ integration boundary remains unresolved before Phase 16.

Acceptance for 15A: source audit and documentation complete; no electrical safety claim. G1 HOLD unchanged.
