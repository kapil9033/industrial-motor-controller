#include "application/six_step_drive.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"
#include <cstdint>
extern "C" {
#include "hall_gpio_adapter.h"
}
namespace {
volatile std::uint32_t& rw(std::uintptr_t a) noexcept {
    return *reinterpret_cast<volatile std::uint32_t*>(a);
}
std::uint32_t read(std::uintptr_t a) noexcept {
    return *reinterpret_cast<volatile const std::uint32_t*>(a);
}
constexpr std::uintptr_t rcc=0x40021000U, tim1=0x40012C00U;
constexpr std::uint32_t tim1_clock=1U<<11U;
// Reuse the previously audited disabled-only sequence. Never select PWM pin AF.
void initialize_disabled() noexcept {
    rw(rcc+0x40U)|=tim1_clock;
    (void)read(rcc+0x40U);
    rw(rcc+0x40U)&=~tim1_clock;
    rw(rcc+0x60U)|=tim1_clock;
    (void)read(rcc+0x60U);
    rw(tim1+0x44U)=0; rw(tim1+0x20U)=0; rw(tim1)=0;
    rw(tim1+0x60U)=0; rw(tim1+0x64U)=0;
}
}
extern "C" {
// Debugger-readable software observations. Not electrical safety evidence.
// No debugger operation or flash is part of this build.
struct CommissioningObservation {
    std::uint32_t samples, cr1, ccer, bdtr, af1, af2;
    std::uint32_t timer_register_mismatch_latched;
    std::uint32_t hall_raw, hall_fault_latched;
    std::uint32_t adc12_clock_enabled, adc_feedback_valid;
    std::uint32_t physical_output_authorized;
};
volatile CommissioningObservation commissioning_observation{};
}
int main() {
    initialize_disabled();
    app::SixStepDrive drive(mc::profiles::DB42S03HallProfile::observed_sequence);
    drive.disable();
    // Existing Hall input-only adapter; no PWM GPIO or analog configuration.
    stm32g474re_hall_gpio_init_after_electrical_verification();
    for (;;) {
        auto& o=commissioning_observation;
        o.cr1=read(tim1); o.ccer=read(tim1+0x20U); o.bdtr=read(tim1+0x44U);
        o.af1=read(tim1+0x60U); o.af2=read(tim1+0x64U);
        if(o.cr1 || o.ccer || o.bdtr || o.af1 || o.af2) {
            o.timer_register_mismatch_latched=1;
            drive.disable();
        }
        const auto raw=stm32g474re_hall_gpio_read_raw();
        drive.sample_hall(raw);
        o.hall_raw=raw;
        if(drive.has_fault()) o.hall_fault_latched=1;
        // RM0440 RCC_AHB2ENR ADC12EN bit 13. Inspect clock only.
        // No ADC conversions, current scaling or false valid samples.
        o.adc12_clock_enabled=(read(rcc+0x4CU)>>13U)&1U;
        o.adc_feedback_valid=0;
        o.physical_output_authorized=0;
        ++o.samples;
    }
}
