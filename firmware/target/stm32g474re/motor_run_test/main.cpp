#include "application/motor_run_executor.hpp"
#include "application/six_step_drive.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"
#include "motor_control/six_step_commutation.hpp"
#include "stm32_tim1_pwm_adapter.hpp"

#include <cstdint>

#ifndef M55_ENABLE_MOTOR_OUTPUT
#define M55_ENABLE_MOTOR_OUTPUT 0
#endif

namespace {

constexpr std::uintptr_t kRcc = 0x40021000U;
constexpr std::uintptr_t kTim1 = 0x40012C00U;
constexpr std::uintptr_t kGpioA = 0x48000000U;

std::uint32_t read_register(std::uintptr_t address) noexcept
{
    return *reinterpret_cast<volatile const std::uint32_t*>(address);
}

bool preview_hall_is_valid(std::uint8_t hall_state) noexcept
{
    for (const std::uint8_t valid_state :
         mc::profiles::DB42S03HallProfile::observed_sequence) {
        if (hall_state == valid_state) {
            return true;
        }
    }
    return false;
}

std::uint32_t pack_pattern(const mc::GatePattern& pattern) noexcept
{
    const auto pack_phase = [](mc::PhaseInputs phase) noexcept {
        return (phase.hin ? 1U : 0U) | (phase.lin ? 2U : 0U);
    };
    return pack_phase(pattern.u) |
           (pack_phase(pattern.v) << 2U) |
           (pack_phase(pattern.w) << 4U);
}

} // namespace

extern "C" {

struct MotorRunTestObservation {
    std::uint32_t samples;
    std::uint32_t initialization_ok;
    std::uint32_t rcc_cr;
    std::uint32_t rcc_cfgr;
    std::uint32_t gpioa_moder;
    std::uint32_t gpioa_afrl;
    std::uint32_t gpioa_idr;
    std::uint32_t tim1_cr1;
    std::uint32_t tim1_ccer;
    std::uint32_t tim1_psc;
    std::uint32_t tim1_arr;
    std::uint32_t tim1_bdtr;
    std::uint32_t tim1_sr;
    std::uint32_t tim1_af1;
    std::uint32_t tim1_af2;
    std::uint32_t timer_register_mismatch_latched;
    std::uint32_t motor_output_enabled;
    std::uint32_t bkin_flag;
    std::uint32_t runtime_gate_armed;
    std::uint32_t commutation_table_valid;
    std::uint32_t executor_table_configured;
    std::uint32_t physical_mapping_qualified;
    std::uint32_t preview_hall_state;
    std::uint32_t preview_direction;
    std::uint32_t preview_hall_valid;
    std::uint32_t preview_pattern;
    std::uint32_t nominal_tim1_clock_hz;
    std::uint32_t configured_pwm_frequency_hz;
    std::uint32_t configured_deadtime_dtg;
    std::uint32_t configured_deadtime_ns;
};

volatile MotorRunTestObservation motor_run_test_observation{};
volatile std::uint32_t motor_run_preview_hall_state{6U};
volatile std::uint32_t motor_run_preview_direction{0U};

}

int main()
{
    static_assert(M55_ENABLE_MOTOR_OUTPUT == 0,
                  "M55 motor output must remain compile-disabled");
    static_assert(!mc::profiles::DB42S03HallProfile::physical_mapping_qualified,
                  "DB42S03 physical phase/Hall mapping remains unqualified");

    target::Stm32Tim1PwmAdapter pwm_output;
    const bool initialization_ok = pwm_output.initialize();
    target::Tim1BreakFaultInput fault_input;
    app::SixStepDrive drive{mc::profiles::DB42S03HallProfile::observed_sequence};
    app::MotorRunExecutor executor{drive, pwm_output, fault_input};
    mc::SixStepCommutator preview{
        mc::profiles::DB42S03HallProfile::observed_sequence};
    const bool commutation_table_valid =
        preview.configure(mc::profiles::DB42S03HallProfile::commutation_table);

    bool executor_table_configured = false;
    if (initialization_ok) {
        executor_table_configured = executor.configure_commutation(
            mc::profiles::DB42S03HallProfile::commutation_table);
        if (executor_table_configured) {
            (void)executor.set_pwm(
                {target::kTim1PwmFrequencyHz, 0.02F});
        }
    }

    const app::MotorRunPrerequisites unqualified_prerequisites{};
    (void)executor.arm_motor_run(unqualified_prerequisites);
    (void)executor.disable();

    for (;;) {
        (void)executor.poll_hardware_fault();

        const std::uint8_t preview_hall =
            static_cast<std::uint8_t>(motor_run_preview_hall_state);
        const auto preview_direction =
            motor_run_preview_direction == 0U
                ? mc::CommutationDirection::Forward
                : mc::CommutationDirection::Reverse;
        const mc::GatePattern preview_pattern =
            preview.output_for(preview_hall, preview_direction);

        auto& observation = motor_run_test_observation;
        observation.rcc_cr = read_register(kRcc);
        observation.rcc_cfgr = read_register(kRcc + 0x04U);
        observation.gpioa_moder = read_register(kGpioA);
        observation.gpioa_afrl = read_register(kGpioA + 0x20U);
        observation.gpioa_idr = read_register(kGpioA + 0x10U);
        observation.tim1_cr1 = read_register(kTim1);
        observation.tim1_ccer = read_register(kTim1 + 0x20U);
        observation.tim1_psc = read_register(kTim1 + 0x28U);
        observation.tim1_arr = read_register(kTim1 + 0x2CU);
        observation.tim1_bdtr = read_register(kTim1 + 0x44U);
        observation.tim1_sr = read_register(kTim1 + 0x10U);
        observation.tim1_af1 = read_register(kTim1 + 0x60U);
        observation.tim1_af2 = read_register(kTim1 + 0x64U);
        observation.initialization_ok = initialization_ok ? 1U : 0U;
        observation.motor_output_enabled =
            (observation.tim1_bdtr & (1U << 15U)) != 0U ? 1U : 0U;
        observation.bkin_flag =
            (observation.tim1_sr & (1U << 7U)) != 0U ? 1U : 0U;
        observation.runtime_gate_armed =
            drive.motor_run_armed() ? 1U : 0U;
        observation.commutation_table_valid =
            commutation_table_valid ? 1U : 0U;
        observation.executor_table_configured =
            executor_table_configured ? 1U : 0U;
        observation.physical_mapping_qualified =
            mc::profiles::DB42S03HallProfile::physical_mapping_qualified
                ? 1U
                : 0U;
        observation.preview_hall_state = preview_hall;
        observation.preview_direction =
            motor_run_preview_direction == 0U ? 0U : 1U;
        observation.preview_hall_valid =
            preview_hall_is_valid(preview_hall) ? 1U : 0U;
        observation.preview_pattern = pack_pattern(preview_pattern);
        observation.nominal_tim1_clock_hz = target::kTim1ClockHz;
        observation.configured_pwm_frequency_hz =
            target::kTim1PwmFrequencyHz;
        observation.configured_deadtime_dtg = target::kTim1DeadtimeDtg;
        observation.configured_deadtime_ns = target::tim1_deadtime_ns();

        const std::uint32_t expected_bdtr =
            (1U << 12U) | (1U << 11U) | (1U << 10U) |
            target::kTim1DeadtimeDtg;
        if ((observation.rcc_cr & ((1U << 10U) | (1U << 24U))) !=
                (1U << 10U) ||
            (observation.rcc_cfgr & ((3U << 0U) | (3U << 2U) |
                                     (7U << 11U))) != 0U ||
            observation.tim1_cr1 != 0x81U ||
            observation.tim1_ccer != 0x0DDDU ||
            observation.tim1_psc != target::kTim1Prescaler ||
            observation.tim1_arr != target::kTim1AutoReload ||
            (observation.tim1_bdtr & 0xFFFFU) != expected_bdtr ||
            (observation.tim1_bdtr & (1U << 15U)) != 0U ||
            observation.tim1_af1 != 0U || observation.tim1_af2 != 0U ||
            ((observation.gpioa_moder >> 12U) & 3U) != 2U ||
            ((observation.gpioa_afrl >> 24U) & 0xFFU) != 0x66U) {
            observation.timer_register_mismatch_latched = 1U;
        }

        ++observation.samples;
        __asm volatile("nop");
    }
}
