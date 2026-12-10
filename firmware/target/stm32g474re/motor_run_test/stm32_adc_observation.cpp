#include "stm32_adc_observation.hpp"
#include "stm32_tim1_pwm_adapter.hpp"

#if !defined(M55_ENABLE_MOTOR_OUTPUT)
#error "Motor output flag must be defined by target CMake"
#endif
namespace target {
namespace {
// STM32G4 peripheral base addresses (RM0440 memory map).
constexpr std::uintptr_t rcc=0x40021000U, gpioa=0x48000000U,
    gpioc=0x48000800U, adc=0x50000000U, common=0x50000300U;
volatile std::uint32_t& reg(std::uintptr_t a) noexcept {
    return *reinterpret_cast<volatile std::uint32_t*>(a);
}
bool wait_mask(std::uintptr_t a,std::uint32_t mask,bool set) noexcept {
    for (unsigned i=0;i<100000U;++i)
        if (((reg(a)&mask)!=0U)==set) return true;
    return false;
}
}
bool Stm32AdcObservation::initialize() noexcept {
    // Requires existing nominal HSI16/HCLK setup; do not change clock tree.
    // RCC_CFGR: expect HSI16 system clock and undivided HCLK.
    if ((reg(rcc+0x04U)&((3U<<2U)|(15U<<4U)))!=0U) {failed_=true;return false;}
    // RCC_AHB2ENR: enable GPIOA, GPIOC and ADC12 peripheral clocks.
    reg(rcc+0x4CU)|=(1U<<0U)|(1U<<2U)|(1U<<13U);
    (void)reg(rcc+0x4CU);
    // PA0, PC1, PC0: analog inputs, no pull resistors.
    reg(gpioa)|=3U;reg(gpioa+0x0CU)&=~3U;
    reg(gpioc)|=15U;reg(gpioc+0x0CU)&=~15U;
    // ADC_CR.ADEN: this initialization expects ADC1 to be disabled.
    if ((reg(adc+8U)&1U)!=0U) {failed_=true;return false;}
    reg(common+8U)=2U<<16U; // synchronous HCLK/2
    reg(adc+8U)=1U<<28U; // regulator on, exit deep power-down
    // Approximate regulator settling delay; not a measured timing guarantee.
    for (unsigned i=0;i<2048U;++i) __asm volatile("nop");
    reg(adc+8U)|=1U<<31U; // single-ended calibration
    if (!wait_mask(adc+8U,1U<<31U,false)) {failed_=true;return false;}
    // Allow a short delay after ADC calibration completes.
    for (unsigned i=0;i<128U;++i) __asm volatile("nop");
    // ADC_CFGR / CFGR2: default resolution, software trigger, no DMA/oversampling.
    reg(adc+0x0CU)=0U;reg(adc+0x10U)=0U;
    // ADC_SMPR1: sampling-time fields for channels 1, 6 and 7.
    reg(adc+0x14U)=(7U<<3U)|(7U<<18U)|(7U<<21U);
    // ADC_SQR1: three ranks, ADC1 channels 1 (U), 7 (V), 6 (W).
    reg(adc+0x30U)=2U|(1U<<6U)|(7U<<12U)|(6U<<18U);
    // Clear ADC_ISR.ADRDY, enable ADC1, then wait for the ready flag.
    reg(adc)=1U;reg(adc+8U)|=1U;
    ready_=wait_mask(adc,1U,true);failed_=!ready_;
    return ready_;
}
IdleAdcBurstResult Stm32AdcObservation::run_idle_timer_burst() noexcept {
    IdleAdcBurstResult out{};
#if M55_ENABLE_MOTOR_OUTPUT == 0
    // ADC1 regular conversion, TIM1 update TRGO, PC1 candidate shunt route.
    // Register encodings cross-checked against ST CMSIS G474 and LL ADC headers.
    constexpr std::uintptr_t tim1=0x40012C00U, gpio_b=0x48000400U;
    constexpr std::uintptr_t cyccnt=0xE0001004U, dwt_ctrl=0xE0001000U;
    constexpr std::uintptr_t cr=adc+0x08U, cfgr=adc+0x0CU,
        smpr1=adc+0x14U, sqr1=adc+0x30U, dr=adc+0x40U;
    constexpr std::uintptr_t timer_cr2=tim1+0x04U;
    constexpr std::uint32_t aden=1U, adstart=1U<<2U, jadstart=1U<<3U,
        adstp=1U<<4U, eoc=1U<<2U, eos=1U<<3U, ovr=1U<<4U;
    constexpr std::uint32_t mms_mask=0x02000070U, mms_update=2U<<4U;
    // ADC_CFGR EXTSEL=9 (TIM1_TRGO), EXTEN=01 (rising edge).
    constexpr std::uint32_t external_trigger=(9U<<5U)|(1U<<10U);
    // ADC_SMPR1 channel 7: 47.5 cycles + 12.5 conversion cycles at
    // nominal 8 MHz ADC clock = 7.5 us, settling not yet qualified.
    constexpr std::uint32_t sample_time=4U<<21U, single_rank=7U<<6U;
    constexpr std::uint32_t phase_a_mask=(3U<<14U)|(3U<<16U)|(3U<<18U)|(3U<<20U);
    constexpr std::uint32_t phase_b_mask=15U;
    // No motor output and no phase GPIO alternate functions. Do not change
    // BREAK routing, CCER, BDTR, compare values, or GPIO modes in this test.
    if (!ready_ || failed_ || pending_ ||
        (reg(cr)&(aden|adstart|jadstart))!=aden ||
        (reg(dwt_ctrl)&1U)==0U ||
        (reg(gpioa)&phase_a_mask)!=phase_a_mask ||
        (reg(gpio_b)&phase_b_mask)!=phase_b_mask ||
        (reg(tim1+0x44U)&((1U<<15U)|(1U<<14U)|(1U<<13U)|(1U<<12U)))!=(1U<<12U) ||
        (reg(tim1+0x10U)&(1U<<7U))!=0U ||
        reg(tim1+0x60U)!=kTim1Af1Expected ||
        reg(tim1)!=0x81U || reg(tim1+0x28U)!=kTim1Prescaler ||
        reg(tim1+0x2CU)!=kTim1AutoReload || reg(tim1+0x30U)!=0U) {
        out.status=2U; return out;
    }
    const auto old_cr2=reg(timer_cr2), old_cfgr=reg(cfgr),
        old_smpr1=reg(smpr1), old_sqr1=reg(sqr1);
    // ADC configuration is changed only while regular/injected conversion idle.
    reg(cfgr)=external_trigger;
    reg(smpr1)=sample_time;
    reg(sqr1)=single_rank;
    reg(timer_cr2)=(old_cr2&~mms_mask)|mms_update;
    out.adc_cfgr=reg(cfgr);out.tim1_cr2=reg(timer_cr2);
    out.status=3U;
    if (out.adc_cfgr==external_trigger && reg(smpr1)==sample_time &&
        reg(sqr1)==single_rank &&
        out.tim1_cr2==((old_cr2&~mms_mask)|mms_update)) {
        // ADC_ISR W1C: discard only ADC conversion flags, never TIM1 BIF.
        reg(adc)=eoc|eos|ovr;
        reg(cr)|=adstart; // Arm regular group; conversions come from TRGO.
        out.status=1U;
        for (std::uint32_t n=0;n<app::IdleAdcBurst::target_count;++n) {
            const auto wait_start=reg(cyccnt);
            bool received=false;
            // Both a CPU-cycle deadline and a finite iteration bound.
            for (std::uint32_t spin=0;spin<100000U;++spin) {
                const auto flags=reg(adc);
                if ((flags&ovr)!=0U) {out.status=5U;break;}
                if ((reg(tim1+0x10U)&(1U<<7U))!=0U) {out.status=2U;break;}
                if ((flags&eoc)!=0U) {
                    const auto code=reg(dr)&0xFFFU;
                    const auto cycle=reg(cyccnt);
                    reg(adc)=eos;
                    if ((flags&eos)==0U || !out.stats.add(code,cycle)) out.status=6U;
                    received=true;break;
                }
                // 4 nominal periods (200 us) for a missing event.
                if (static_cast<std::uint32_t>(reg(cyccnt)-wait_start)>=3200U) break;
            }
            if (out.status!=1U) break;
            if (!received) {out.status=4U;break;}
        }
        if (out.status==1U && !out.stats.complete()) out.status=6U;
    }
    // Stop accepting ADC triggers before restoring software-triggered setup.
    if ((reg(cr)&adstart)!=0U) reg(cr)|=adstp;
    const bool stopped=wait_mask(cr,adstart|adstp,false);
    reg(timer_cr2)=old_cr2; // Restore only the original master-mode register.
    if (stopped) {
        reg(adc)=eoc|eos|ovr;
        reg(cfgr)=old_cfgr;reg(smpr1)=old_smpr1;reg(sqr1)=old_sqr1;
        out.restored=(reg(cfgr)==old_cfgr && reg(smpr1)==old_smpr1 &&
            reg(sqr1)==old_sqr1 && reg(timer_cr2)==old_cr2)?1U:0U;
    }
    if (out.restored==0U) {failed_=true;out.status=7U;}
#endif
    return out;
}
app::RawCurrentFrame Stm32AdcObservation::poll(std::uint64_t now) noexcept {
    if (!ready_ || failed_) return {};
    if (!pending_) {
        // ADC_ISR: clear EOC, EOS and OVR flags before starting a new frame.
        reg(adc)=(1U<<2U)|(1U<<3U)|(1U<<4U);
        frame_={};index_=0;started_=now;pending_=true;
        reg(adc+8U)|=1U<<2U; // ADC_CR.ADSTART: begin regular conversion.
        return {};
    }
    const auto flags=reg(adc); // ADC_ISR: conversion and error status.
    // Overrun, missing sequence, or clock rollback invalidates this stream.
    if ((flags&(1U<<4U)) || now<started_ || now-started_>10000U) {
        failed_=true;pending_=false;return {};
    }
    if (!(flags&(1U<<2U))) return {}; // EOC: no new conversion yet.
    if (index_>=3U) {failed_=true;return {};}
    // ADC_DR: read the raw 12-bit conversion result, not calibrated amperes.
    frame_.code[index_++]=static_cast<std::uint16_t>(reg(adc+0x40U)&0xFFFU);
    if (index_!=3U) {
        if (flags&(1U<<3U)) failed_=true;
        return {};
    }
    pending_=false;
    // EOS must accompany the final rank of the three-channel frame.
    if (!(flags&(1U<<3U))) {failed_=true;return {};}
    frame_.timestamp_us=started_;frame_.valid=true;
    // Software-triggered sequence: never claim PWM-synchronized control feedback.
    frame_.pwm_synchronized=false;
    return frame_;
}
}
