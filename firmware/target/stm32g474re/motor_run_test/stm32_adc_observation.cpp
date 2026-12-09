#include "stm32_adc_observation.hpp"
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
