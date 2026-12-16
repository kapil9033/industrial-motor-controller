#include "application/motor_run_executor.hpp"
#include "application/adc_diagnostic_statistics.hpp"
#include "application/motor_run_configuration.hpp"
#include "application/six_step_drive.hpp"
#include "communication/hall_telemetry.hpp"
#include "communication/motor_command_parser.hpp"
#include "motor_control/hall_decoder.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"
#include "motor_control/six_step_commutation.hpp"
#include "motor_control/six_step_current_controller.hpp"
#include "stm32_tim1_pwm_adapter.hpp"
#include "bench_console.hpp"
#include "stm32_adc_observation.hpp"
#include "motor_control/hall_speed_tracker.hpp"

#include <cstdint>

extern "C" {
#include "hall_gpio_adapter.h"
}

#if !defined(M55_ENABLE_MOTOR_OUTPUT)
#error "M55_ENABLE_MOTOR_OUTPUT must be supplied by motor_run_test/CMakeLists.txt"
#endif
static_assert(M55_ENABLE_MOTOR_OUTPUT == 0 || M55_ENABLE_MOTOR_OUTPUT == 1,
              "Motor output build flag must be 0 or 1");

#ifndef M55_ENABLE_HALL_GPIO
#define M55_ENABLE_HALL_GPIO 1
#endif

#if M55_ENABLE_MOTOR_OUTPUT
// Bench first-spin build: every parameter comes from motor_run_test/CMakeLists.txt.
// They are the values the image boots with; the operator changes them at run time
// over the UART (see bench_console.hpp and README.md). Only the duty ceiling is fixed.
#if !defined(M55_BENCH_DUTY_PERCENT) || !defined(M55_BENCH_MAX_DUTY_PERCENT) || \
    !defined(M55_BENCH_MAX_RUN_MS) || !defined(M55_BENCH_HALL_STALE_MS)
#error "Bench parameters must be supplied by motor_run_test/CMakeLists.txt"
#endif
#if !M55_ENABLE_HALL_GPIO
#error "A motor-output build requires M55_ENABLE_HALL_GPIO=ON (Hall commutation)"
#endif
#if !defined(M55_BENCH_REVERSE)
#error "M55_BENCH_REVERSE must be supplied by motor_run_test/CMakeLists.txt"
#endif
#if !defined(M55_BENCH_SWEEP) || !defined(M55_BENCH_SWEEP_STEP_MS) || \
    !defined(M55_BENCH_SWEEP_ONLY_STEP)
#error "Bench sweep parameters must be supplied by motor_run_test/CMakeLists.txt"
#endif
static_assert(M55_BENCH_MAX_DUTY_PERCENT >= 1 && M55_BENCH_MAX_DUTY_PERCENT <= 20,
              "Bench duty ceiling must be 1..20 percent");
static_assert(M55_BENCH_DUTY_PERCENT >= 1 && M55_BENCH_DUTY_PERCENT <= M55_BENCH_MAX_DUTY_PERCENT,
              "Boot duty must be 1..M55_BENCH_MAX_DUTY_PERCENT");
static_assert(M55_BENCH_SWEEP_STEP_MS >= 50 && M55_BENCH_SWEEP_STEP_MS <= 5000,
              "Sweep step must be 50..5000 ms");
static_assert(M55_BENCH_SWEEP_ONLY_STEP >= -1 && M55_BENCH_SWEEP_ONLY_STEP <= 5,
              "Sweep only-step must be -1 (all) or 0..5");
static_assert(M55_BENCH_MAX_RUN_MS >= 100 && M55_BENCH_MAX_RUN_MS <= 60000,
              "Bench run limit must be 0.1 .. 60 s");
static_assert(M55_BENCH_HALL_STALE_MS >= 50 && M55_BENCH_HALL_STALE_MS <= 5000,
              "Hall stale timeout must be 50 .. 5000 ms");
#endif


namespace {

#if M55_ENABLE_MOTOR_OUTPUT
// True electrical reversal: the same phase pairs with high and low side swapped, i.e. the
// forward pattern three commutation steps (180 degrees) away. The profile's own "reverse"
// table is the forward table shifted by one step (reverse[i] == forward[i-1]); on the bench
// that still drove the rotor the same way (reduced torque), so it is not used here.
mc::CommutationTable bench_reversed_table(const mc::CommutationTable& source) noexcept
{
    mc::CommutationTable table = source;
    for (std::size_t index = 0U; index < table.forward.size(); ++index) {
        table.forward[index] = source.forward[(index + 3U) % table.forward.size()];
    }
    return table;
}
#endif

constexpr std::uintptr_t kRcc = 0x40021000U;
constexpr std::uintptr_t kTim1 = 0x40012C00U;
constexpr std::uintptr_t kGpioA = 0x48000000U;
constexpr std::uintptr_t kUsart2 = 0x40004400U;

// Cortex-M4 CoreDebug / Data Watchpoint and Trace (DWT) registers.
constexpr std::uintptr_t kCoreDebugDemcr = 0xE000EDFCU; // Debug Exception and Monitor Control
constexpr std::uintptr_t kDwtCtrl = 0xE0001000U;       // DWT control register
constexpr std::uintptr_t kDwtCyccnt = 0xE0001004U;     // 32-bit CPU cycle counter
constexpr std::uint32_t kTraceEnable = 1U << 24U;      // DEMCR.TRCENA
constexpr std::uint32_t kCycleCounterEnable = 1U;      // DWT_CTRL.CYCCNTENA
constexpr std::uint32_t kNominalCyclesPerUs = 16U;      // HSI16 core clock / 1 MHz
constexpr std::uint32_t kHallObservationTimeoutUs = 1'000'000U; // 1 s; observation only

constexpr std::uint32_t kLedPin = 5U;
constexpr std::uint32_t kUartTxPin = 2U;
constexpr std::uint32_t kUartRxPin = 3U;
constexpr std::uint32_t kUsartReceiveEnable = 1U << 2U;
constexpr std::uint32_t kUsartRxReady = 1U << 5U; // USART_ISR.RXNE: received byte available
constexpr std::uint32_t kUsartRxErrors = 0x0FU; // USART_ISR PE, FE, NE, ORE error flags
constexpr std::uint32_t kUsart2Enable = 1U << 17U;
constexpr std::uint32_t kUsartEnable = 1U << 0U;
constexpr std::uint32_t kUsartTransmitEnable = 1U << 3U;
constexpr std::uint32_t kUsartTxReady = 1U << 7U;
constexpr std::uint32_t kTim1UpdateFlag = 1U;
constexpr std::uint32_t kTimerTicksPerSecond = 20'000U;
constexpr std::uint32_t kLedToggleTicks = kTimerTicksPerSecond / 2U;
constexpr std::uint32_t kDebugQueueCapacity = 256U;

mc::HallDecoder hall_decoder{
    mc::profiles::DB42S03HallProfile::observed_sequence};
communication::HallTelemetryQueue hall_telemetry;

enum class UartFrame : std::uint8_t {
    None,
    Hall,
    Heartbeat,
    Debug
};

UartFrame uart_frame{UartFrame::None};
char uart_pending_char{'\0'};
bool uart_char_pending{false};
char debug_queue[kDebugQueueCapacity]{};
std::uint32_t debug_queue_head{0U};
std::uint32_t debug_queue_tail{0U};
std::uint32_t debug_report_drops{0U};
char heartbeat_frame[32]{};
std::uint32_t heartbeat_frame_length{0U};
std::uint32_t heartbeat_frame_index{0U};
bool heartbeat_frame_pending{false};
#if M55_ENABLE_HALL_GPIO
std::uint8_t previous_hall_state{0xFFU};
#endif
std::uint32_t heartbeat_count{0U};
std::uint32_t heartbeat_report_drops{0U};
std::uint32_t heartbeat_timer_ticks{0U};
std::uint32_t led_timer_ticks{0U};
bool led_is_on{false};

std::uint32_t read_register(std::uintptr_t address) noexcept
{
    return *reinterpret_cast<volatile const std::uint32_t*>(address);
}

void write_register(std::uintptr_t address, std::uint32_t value) noexcept
{
    *reinterpret_cast<volatile std::uint32_t*>(address) = value;
}

void gpio_and_uart_init() noexcept
{
    constexpr std::uint32_t led_mode_mask = 3U << (kLedPin * 2U);
    constexpr std::uint32_t tx_mode_mask = 3U << (kUartTxPin * 2U);
    constexpr std::uint32_t tx_af_mask = 15U << (kUartTxPin * 4U);
    constexpr std::uint32_t rx_mode_mask = 3U << (kUartRxPin * 2U);
    constexpr std::uint32_t rx_af_mask = 15U << (kUartRxPin * 4U);

    write_register(kGpioA + 0x18U, 1U << (kLedPin + 16U));
    auto& gpioa_moder =
        *reinterpret_cast<volatile std::uint32_t*>(kGpioA);
    gpioa_moder = (gpioa_moder & ~led_mode_mask) |
                  (1U << (kLedPin * 2U));
    auto& gpioa_otyper =
        *reinterpret_cast<volatile std::uint32_t*>(kGpioA + 0x04U);
    gpioa_otyper &= ~(1U << kLedPin);
    auto& gpioa_pupdr =
        *reinterpret_cast<volatile std::uint32_t*>(kGpioA + 0x0CU);
    gpioa_pupdr &= ~led_mode_mask;

    gpioa_moder = (gpioa_moder & ~tx_mode_mask) |
                  (2U << (kUartTxPin * 2U));
    gpioa_otyper &= ~(1U << kUartTxPin);
    gpioa_pupdr &= ~tx_mode_mask;
    auto& gpioa_afrl =
        *reinterpret_cast<volatile std::uint32_t*>(kGpioA + 0x20U);
    gpioa_afrl = (gpioa_afrl & ~tx_af_mask) |
                 (7U << (kUartTxPin * 4U));

    gpioa_moder = (gpioa_moder & ~rx_mode_mask) | (2U << (kUartRxPin * 2U));
    gpioa_pupdr &= ~rx_mode_mask;
    gpioa_afrl = (gpioa_afrl & ~rx_af_mask) | (7U << (kUartRxPin * 4U));

    auto& rcc_apb1enr1 =
        *reinterpret_cast<volatile std::uint32_t*>(kRcc + 0x58U);
    rcc_apb1enr1 |= kUsart2Enable;
    (void)read_register(kRcc + 0x58U);

    write_register(kUsart2, 0U);
    write_register(kUsart2 + 0x04U, 0U);
    write_register(kUsart2 + 0x08U, 0U);
    write_register(kUsart2 + 0x0CU, 139U);
    // 8-deep RX/TX FIFO (FIFOEN may only be written while UE=0) so back-to-back command
    // bytes are not lost to overrun while the main loop is busy.
    write_register(kUsart2, (1U << 29U) | kUsartTransmitEnable | kUsartReceiveEnable);
    write_register(kUsart2, (1U << 29U) | kUsartTransmitEnable | kUsartReceiveEnable | kUsartEnable);
}

void heartbeat_prepare_frame(std::uint32_t count) noexcept
{
    if (heartbeat_frame_pending) {
        ++heartbeat_report_drops;
        return;
    }

    constexpr char prefix[] = "HEARTBEAT #";
    std::uint32_t index = 0U;
    for (const char character : prefix) {
        if (character == '\0') {
            break;
        }
        heartbeat_frame[index] = character;
        ++index;
    }

    char digits[10]{};
    std::uint32_t digit_count = 0U;
    do {
        digits[digit_count] = static_cast<char>('0' + (count % 10U));
        ++digit_count;
        count /= 10U;
    } while (count != 0U);
    while (digit_count != 0U) {
        --digit_count;
        heartbeat_frame[index] = digits[digit_count];
        ++index;
    }
    heartbeat_frame[index] = '\r';
    heartbeat_frame[index + 1U] = '\n';
    heartbeat_frame_length = index + 2U;
    heartbeat_frame_pending = true;
}

bool uart_queue_debug(const char* message) noexcept
{
    if (message == nullptr) {
        ++debug_report_drops;
        return false;
    }

    std::uint32_t length = 0U;
    while (length < kDebugQueueCapacity && message[length] != '\0') {
        ++length;
    }
    if (length == kDebugQueueCapacity) {
        ++debug_report_drops;
        return false;
    }

    const bool ends_with_newline =
        length != 0U && message[length - 1U] == '\n';
    const bool ends_with_carriage_return =
        length != 0U && message[length - 1U] == '\r';
    const std::uint32_t ending_length =
        ends_with_newline ? 0U : (ends_with_carriage_return ? 1U : 2U);
    const std::uint32_t used =
        (debug_queue_head + kDebugQueueCapacity - debug_queue_tail) %
        kDebugQueueCapacity;
    const std::uint32_t free =
        (kDebugQueueCapacity - 1U) - used;
    if (length + ending_length > free) {
        ++debug_report_drops;
        return false;
    }

    for (std::uint32_t i = 0U; i < length; ++i) {
        debug_queue[debug_queue_head] = message[i];
        debug_queue_head =
            (debug_queue_head + 1U) % kDebugQueueCapacity;
    }
    if (!ends_with_newline) {
        if (!ends_with_carriage_return) {
            debug_queue[debug_queue_head] = '\r';
            debug_queue_head =
                (debug_queue_head + 1U) % kDebugQueueCapacity;
        }
        debug_queue[debug_queue_head] = '\n';
        debug_queue_head =
            (debug_queue_head + 1U) % kDebugQueueCapacity;
    }
    return true;
}

bool uart_debug_try_pop(char& value) noexcept
{
    if (debug_queue_tail == debug_queue_head) {
        return false;
    }

    value = debug_queue[debug_queue_tail];
    debug_queue_tail =
        (debug_queue_tail + 1U) % kDebugQueueCapacity;
    return true;
}

bool uart_queue_debug_u32(const char* label, std::uint32_t value) noexcept
{
    if (label == nullptr) {
        ++debug_report_drops;
        return false;
    }

    char line[80]{};
    std::uint32_t length = 0U;
    const auto append = [&line, &length](char character) noexcept {
        if (length + 1U >= sizeof(line)) {
            return false;
        }
        line[length] = character;
        ++length;
        return true;
    };

    for (std::uint32_t label_index = 0U;
         label[label_index] != '\0'; ++label_index) {
        if (!append(label[label_index])) {
            ++debug_report_drops;
            return false;
        }
    }
    if (!append('=')) {
        ++debug_report_drops;
        return false;
    }

    char digits[10]{};
    std::uint32_t digit_count = 0U;
    do {
        digits[digit_count] = static_cast<char>('0' + (value % 10U));
        ++digit_count;
        value /= 10U;
    } while (value != 0U);
    while (digit_count != 0U) {
        --digit_count;
        if (!append(digits[digit_count])) {
            ++debug_report_drops;
            return false;
        }
    }
    if (!append('\r') || !append('\n')) {
        ++debug_report_drops;
        return false;
    }

    line[length] = '\0';
    return uart_queue_debug(line);
}

void heartbeat_tick() noexcept
{
    if ((read_register(kTim1 + 0x10U) & kTim1UpdateFlag) == 0U) {
        return;
    }
    auto& tim1_sr =
        *reinterpret_cast<volatile std::uint32_t*>(kTim1 + 0x10U);
    tim1_sr &= ~kTim1UpdateFlag;

    ++led_timer_ticks;
    if (led_timer_ticks >= kLedToggleTicks) {
        led_timer_ticks = 0U;
        led_is_on = !led_is_on;
        write_register(
            kGpioA + 0x18U,
            1U << (kLedPin + (led_is_on ? 0U : 16U)));
    }

    ++heartbeat_timer_ticks;
    if (heartbeat_timer_ticks >= kTimerTicksPerSecond) {
        heartbeat_timer_ticks = 0U;
        ++heartbeat_count;
        heartbeat_prepare_frame(heartbeat_count);
    }
}

void uart_transmit_task() noexcept
{
    if (!uart_char_pending) {
        if (uart_frame == UartFrame::None) {
            if (hall_telemetry.try_pop(uart_pending_char)) {
                uart_frame = UartFrame::Hall;
                uart_char_pending = true;
            } else if (uart_debug_try_pop(uart_pending_char)) {
                uart_frame = UartFrame::Debug;
                uart_char_pending = true;
            } else if (heartbeat_frame_pending) {
                uart_frame = UartFrame::Heartbeat;
                heartbeat_frame_pending = false;
                heartbeat_frame_index = 0U;
                uart_pending_char = heartbeat_frame[heartbeat_frame_index];
                ++heartbeat_frame_index;
                uart_char_pending = true;
            }
        } else if (uart_frame == UartFrame::Hall) {
            uart_char_pending = hall_telemetry.try_pop(uart_pending_char);
        } else if (uart_frame == UartFrame::Debug) {
            uart_char_pending = uart_debug_try_pop(uart_pending_char);
        } else if (uart_frame == UartFrame::Heartbeat &&
                   heartbeat_frame_index < heartbeat_frame_length) {
            uart_pending_char = heartbeat_frame[heartbeat_frame_index];
            ++heartbeat_frame_index;
            uart_char_pending = true;
        }
    }

    if (!uart_char_pending ||
        (read_register(kUsart2 + 0x1CU) & kUsartTxReady) == 0U) {
        return;
    }
    write_register(
        kUsart2 + 0x28U,
        static_cast<std::uint32_t>(
            static_cast<std::uint8_t>(uart_pending_char)));
    const bool frame_complete = uart_pending_char == '\n';
    uart_char_pending = false;
    if (frame_complete) {
        uart_frame = UartFrame::None;
    }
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
    std::uint32_t hall_gpio_enabled;
    std::uint32_t hall_state;
    std::uint32_t hall_valid;
    std::uint32_t hall_transition_count;
    std::uint32_t hall_direction;
    std::uint32_t hall_error_count;
    std::uint32_t hall_telemetry_dropped_frames;
    std::uint32_t heartbeat_count;
    std::uint32_t heartbeat_report_drops;
    std::uint32_t debug_report_drops;
    std::uint32_t nominal_tim1_clock_hz;
    std::uint32_t configured_pwm_frequency_hz;
    std::uint32_t configured_deadtime_dtg;
    std::uint32_t configured_deadtime_ns;
    std::uint32_t adc_observation_ready, adc_observation_failed, adc_frames;
    std::uint32_t adc_u_raw, adc_v_raw, adc_w_raw;
    std::uint32_t speed_observation_valid, feedback_preview_status;
    float observed_rpm, preview_current_a, preview_duty;
    // Appended fields: keep the original debugger observation offsets intact.
    std::uint32_t adc_raw_valid, adc_pwm_synchronized;
    std::uint32_t adc_sample_age_us;
    // Separate diagnostic readiness from motor-output readiness.
    std::uint32_t tim1_init_failure_mask, bkin_pa6_level;
    std::uint32_t hall_mapping_valid, adc_init_attempted;
    // Installed jumper topology, not a qualified current feedback configuration.
    std::uint32_t installed_current_sense_topology, current_feedback_qualified;
    std::uint32_t adc_stats_count, adc_min[3], adc_max[3];
    std::uint32_t adc_max_frame_interval_us, adc_stats_timing_invalid;
    std::uint32_t break_trace_valid, break_af1_reset, break_af1_configured;
    std::uint32_t break_sr_before_enable, break_sr_after_enable, break_sr_after_counter;
    std::uint32_t break_pa6_before_enable, break_pa6_after_enable;
    std::uint32_t phase_gpio_analog_mode;
    std::uint32_t idle_adc_burst_status, idle_adc_burst_restored;
    std::uint32_t idle_adc_burst_count, idle_adc_burst_min, idle_adc_burst_max, idle_adc_burst_mean;
    std::uint32_t idle_adc_burst_min_cycles, idle_adc_burst_max_cycles, idle_adc_burst_interval_errors;
    std::uint32_t idle_adc_burst_cfgr, idle_adc_burst_tim1_cr2;
};

volatile MotorRunTestObservation motor_run_test_observation{};
volatile std::uint32_t motor_run_preview_hall_state{6U};
volatile std::uint32_t motor_run_preview_direction{0U};

}

int main()
{
    target::Stm32Tim1PwmAdapter pwm_output;
    const bool initialization_ok = pwm_output.initialize();
    gpio_and_uart_init();
#if M55_ENABLE_HALL_GPIO
    stm32g474re_hall_gpio_init_after_electrical_verification();
#endif
    target::Tim1BreakFaultInput fault_input;
    app::SixStepDrive drive{mc::profiles::DB42S03HallProfile::observed_sequence};
    app::MotorRunExecutor executor{drive, pwm_output, fault_input};
    mc::SixStepCommutator preview{
        mc::profiles::DB42S03HallProfile::observed_sequence};
    const bool commutation_table_valid =
        preview.configure(mc::profiles::DB42S03HallProfile::commutation_table);

    const app::StagedMotorRunConfiguration run_configuration{};
    mc::SixStepCurrentController current_controller;
    const bool current_loop_configured = current_controller.configure(
        run_configuration.current_loop,
        run_configuration.limits.phase_current_continuous_a,
        run_configuration.limits.max_duty_fraction);
    const bool current_stage_ready =
        current_loop_configured &&
        run_configuration.complete_for(app::MotorControlStage::CurrentLoop);

    bool executor_table_configured = false;
    if (initialization_ok) {
        executor_table_configured = executor.configure_commutation(
            mc::profiles::DB42S03HallProfile::commutation_table);
    }

#if M55_ENABLE_MOTOR_OUTPUT
    (void)current_stage_ready; // Waived in the bench build; see the bench waiver below.
#endif
    // Fixed bench duty at the TIM1 frequency (20 kHz). set_pwm() disarms the gate,
    // so it must run before arm_motor_run() below.
    bool executor_pwm_configured = true;
#if M55_ENABLE_MOTOR_OUTPUT
    executor_pwm_configured = initialization_ok && executor.set_pwm(
        mc::PwmSettings{target::kTim1PwmFrequencyHz,
                        static_cast<float>(M55_BENCH_DUTY_PERCENT) / 100.0F});
#endif

#if M55_ENABLE_MOTOR_OUTPUT
    // BENCH-ONLY WAIVER: the staged qualification items (independent inhibit, ADC
    // calibration, hardware overcurrent trip, bus monitor, mechanical guard, current
    // loop) are NOT verified in this build. They are asserted here so that the first
    // spin is possible; the bench operator is responsible for a current-limited supply
    // and guarding. Software BKIN/BIF polling, the duty cap, the run-time limit and the
    // Hall-stale stop below remain active. Remove this block as each item gets verified.
    const app::MotorRunPrerequisites qualified_prerequisites{
        commutation_table_valid, true, true, true, true, true, true, true, true, true};
#else
    const app::MotorRunPrerequisites qualified_prerequisites{
        commutation_table_valid &&
            run_configuration.commutation_table_qualified,
        mc::profiles::DB42S03HallProfile::physical_mapping_qualified &&
            run_configuration.hall_mapping_verified,
        run_configuration.independent_inhibit.complete(),
        run_configuration.timer_break_verified,
        run_configuration.current_sense.complete(),
        run_configuration.overcurrent_trip.complete(),
        run_configuration.bus_voltage_monitor_verified &&
            run_configuration.limits.complete(),
        run_configuration.mechanical_guard_verified,
        false,
        current_stage_ready};
#endif
    (void)executor.arm_motor_run(qualified_prerequisites);
    communication::MotorCommandParser command_parser;
    // Dedicated cycle-counter observation clock, nominal HSI16, not a control deadline source.
    auto& demcr = *reinterpret_cast<volatile std::uint32_t*>(kCoreDebugDemcr);
    auto& dwt_control = *reinterpret_cast<volatile std::uint32_t*>(kDwtCtrl);
    demcr |= kTraceEnable;          // Enable access to trace hardware.
    dwt_control |= kCycleCounterEnable; // Start counting processor cycles.
    std::uint32_t previous_cycles = read_register(kDwtCyccnt); // Initial counter baseline.
    std::uint64_t elapsed_cycles = 0; // Extended elapsed-cycle accumulator.
    mc::HallSpeedTracker speed_tracker{mc::profiles::DB42S03HallProfile::observed_sequence,
        mc::profiles::DB42S03HallProfile::hall_impulses_per_rev,kHallObservationTimeoutUs};
    target::Stm32AdcObservation adc_observation;
    // Opt-in raw acquisition only; no calibrated/current feedback authorization.
#ifdef M55_ENABLE_ADC_OBSERVATION
    // ADC observation checks its own clock/setup prerequisites. A latched motor
    // BREAK does not prevent reading analog inputs with motor output disabled.
    const bool adc_init_attempted = M55_ENABLE_MOTOR_OUTPUT == 0;
    const bool adc_ready = adc_init_attempted && adc_observation.initialize();
#else
    const bool adc_init_attempted = false;
    const bool adc_ready = false;
#endif
    // Finite startup test before normal polling. No gate output and no
    // control-feedback authorization; a debugger halt can spoil this burst.
    const auto idle_burst = adc_ready && initialization_ok
        ? adc_observation.run_idle_timer_burst() : target::IdleAdcBurstResult{};
    app::FeedbackLoop feedback_preview{run_configuration};
    app::RawCurrentFrame latest_raw{};
    // Diagnostic freshness window only; not a qualified current protection deadline.
    constexpr std::uint64_t kRawObservationMaxAgeUs = 10'000U;
    std::uint32_t adc_frames=0;
    app::AdcDiagnosticStatistics adc_stats{};
    const auto break_trace = pwm_output.break_trace();

#if M55_ENABLE_MOTOR_OUTPUT
    // Bench build: the operator's UART "START" line is the authorization; readiness
    // flags are waived (see the bench waiver above).
    constexpr bool operator_authorized = true;
    const bool hardware_ready = true;
    const bool sensors_ready = true;

    // Boot values come from the build; everything below can be changed over the UART
    // while the motor is idle (SET ..., CONFIG, DEFAULTS; see README.md).
    target::BenchSettings bench_defaults{};
    bench_defaults.mode = (M55_BENCH_SWEEP != 0)
        ? ((M55_BENCH_SWEEP_ONLY_STEP >= 0) ? target::BenchMode::Hold : target::BenchMode::Sweep)
        : target::BenchMode::Run;
    bench_defaults.hold_index = (M55_BENCH_SWEEP_ONLY_STEP >= 0)
        ? static_cast<std::uint8_t>(M55_BENCH_SWEEP_ONLY_STEP) : 0U;
    bench_defaults.reverse = (M55_BENCH_REVERSE != 0);
    bench_defaults.duty_percent = M55_BENCH_DUTY_PERCENT;
    bench_defaults.max_run_ms = M55_BENCH_MAX_RUN_MS;
    bench_defaults.stale_ms = M55_BENCH_HALL_STALE_MS;
    bench_defaults.step_ms = M55_BENCH_SWEEP_STEP_MS;
    target::BenchConsole bench_console{bench_defaults, M55_BENCH_MAX_DUTY_PERCENT};
    const mc::CommutationTable bench_forward_table =
        mc::profiles::DB42S03HallProfile::commutation_table;
    const mc::CommutationTable bench_reverse_table = bench_reversed_table(bench_forward_table);

    // Latched at START from the settings above.
    std::uint64_t bench_max_run_us = 0U;
    std::uint64_t bench_stale_us = 0U;
    std::uint64_t bench_run_start_us = 0U;
    std::uint64_t bench_last_hall_change_us = 0U;
    std::uint64_t bench_last_hall_report_us = 0U;
    std::uint64_t bench_last_rpm_report_us = 0U;

    // Open-loop bring-up (mode SWEEP / HOLDn): patterns are applied on a timer, Hall is
    // only reported. Same duty ceiling, BREAK polling and bounded time as the Hall run.
    // Report lines are queued and sent one per loop pass so a burst cannot overflow the UART queue.
    struct SweepReportLine { const char* label; std::uint32_t value; };
    SweepReportLine sweep_report[32]{};
    std::uint32_t sweep_report_head = 0U;
    std::uint32_t sweep_report_tail = 0U;
    mc::PwmSettings sweep_settings{target::kTim1PwmFrequencyHz, 0.05F};
    const mc::CommutationTable* sweep_table = &bench_forward_table;
    bool sweep_hold = false;
    std::size_t sweep_hold_index = 0U;
    std::uint32_t sweep_total_steps = 12U;
    std::uint64_t sweep_step_us = 0U;
    // Software-triggered ADC1 snapshot of the three configured channels (ch1=PA0, ch7=PC1,
    // ch6=PC0; ranks as set in Stm32AdcObservation::initialize). 32 sets, mean raw counts.
    // Compare "ADC_IDLE_*" (outputs off) with "ADC_RUN_*" (pattern applied): a clear shift
    // means current is flowing in that shunt. Offsets/gains are not qualified.
    // The normal ADC polling path stays off in output builds (adc_ready is false); the sweep
    // initializes the same analog-only setup here for its own blocking snapshots.
    const bool sweep_adc_ready = adc_observation.initialize();
    const auto adc_means = [&](std::uint32_t (&mean)[3]) -> bool {
        constexpr std::uintptr_t kAdc1 = 0x50000000U;
        if (!sweep_adc_ready) { return false; }
        std::uint32_t sum[3] = {0U, 0U, 0U};
        constexpr std::uint32_t kSets = 32U;
        for (std::uint32_t set = 0U; set < kSets; ++set) {
            write_register(kAdc1 + 0x00U, (1U << 2U) | (1U << 3U) | (1U << 4U)); // clear EOC/EOS/OVR
            write_register(kAdc1 + 0x08U, read_register(kAdc1 + 0x08U) | (1U << 2U)); // ADSTART
            for (std::uint32_t rank = 0U; rank < 3U; ++rank) {
                std::uint32_t guard = 200000U;
                while ((read_register(kAdc1 + 0x00U) & (1U << 2U)) == 0U && guard != 0U) { --guard; }
                if (guard == 0U) { return false; }
                sum[rank] += read_register(kAdc1 + 0x40U) & 0xFFFU;
            }
            std::uint32_t guard = 200000U;
            while ((read_register(kAdc1 + 0x00U) & (1U << 3U)) == 0U && guard != 0U) { --guard; }
            if (guard == 0U) { return false; }
        }
        for (std::uint32_t rank = 0U; rank < 3U; ++rank) { mean[rank] = sum[rank] / kSets; }
        return true;
    };
    bool sweep_active = false;
    std::uint32_t sweep_step = 0U;
    std::uint64_t sweep_next_us = 0U;

    const auto print_bench_config = [&]() {
        const target::BenchSettings& cfg = bench_console.settings();
        (void)uart_queue_debug(cfg.mode == target::BenchMode::Run ? "CFG_MODE=RUN"
            : cfg.mode == target::BenchMode::Sweep ? "CFG_MODE=SWEEP" : "CFG_MODE=HOLD");
        if (cfg.mode == target::BenchMode::Hold) {
            (void)uart_queue_debug_u32("CFG_HOLD_INDEX", cfg.hold_index);
        }
        (void)uart_queue_debug(cfg.reverse ? "CFG_DIR=REV" : "CFG_DIR=FWD");
        (void)uart_queue_debug_u32("CFG_DUTY_PCT", cfg.duty_percent);
        (void)uart_queue_debug_u32("CFG_DUTY_MAX_PCT", bench_console.max_duty_percent());
        (void)uart_queue_debug_u32("CFG_RUNMS", cfg.max_run_ms);
        (void)uart_queue_debug_u32("CFG_STALEMS", cfg.stale_ms);
        (void)uart_queue_debug_u32("CFG_STEPMS", cfg.step_ms);
    };
    (void)uart_queue_debug("BENCH BUILD: CONFIG, SET <KEY> <VALUE>, START, STOP");
    (void)uart_queue_debug_u32("INIT_FAIL_MASK", pwm_output.initialization_failures());
#else
    constexpr bool operator_authorized = false;
    const bool hardware_ready = current_stage_ready;
    const bool sensors_ready = run_configuration.current_sense.complete();
#endif

    for (;;) {
        (void)executor.poll_hardware_fault();
        const auto cycles = read_register(kDwtCyccnt); // Read current CPU cycle count.
        // Unsigned subtraction handles one 32-bit counter rollover between reads.
        // Multiple missed wraps or debugger halts can invalidate elapsed-time estimates.
        elapsed_cycles += static_cast<std::uint32_t>(cycles - previous_cycles);
        previous_cycles = cycles;
        const auto now_us = elapsed_cycles / kNominalCyclesPerUs; // Nominal elapsed microseconds.
#if M55_ENABLE_HALL_GPIO
        const std::uint8_t hall_state =
            stm32g474re_hall_gpio_read_raw();
        if (hall_state != previous_hall_state) {
            previous_hall_state = hall_state;
            (void)hall_decoder.update(hall_state);
            (void)speed_tracker.update(hall_state,now_us); // Timestamp Hall transition for RPM estimation.
            executor.sample_hall(hall_state);
#if M55_ENABLE_MOTOR_OUTPUT
            bench_last_hall_change_us = now_us; // Rotation progress for the stale-Hall stop.
#endif
#if M55_ENABLE_MOTOR_OUTPUT
            // While the motor is being commanded, report Hall at most every 200 ms; one line
            // per edge floods the UART and drops other messages at speed.
            const bool hall_report_now =
                executor.output_command_state() != app::MotorOutputCommandState::ActiveCommanded ||
                (now_us - bench_last_hall_report_us) >= 200000U;
            if (hall_report_now) {
                bench_last_hall_report_us = now_us;
                (void)uart_queue_debug_u32("HALL_RAW", hall_state);
                (void)hall_telemetry.try_publish(hall_decoder.snapshot());
            }
#else
            (void)uart_queue_debug_u32("HALL_RAW", hall_state);
            (void)hall_telemetry.try_publish(hall_decoder.snapshot());
#endif
        }
#endif
        // Bounded UART receive: at most one byte per loop, independent of Hall edges.
        const auto uart_status=read_register(kUsart2 + 0x1CU); // USART_ISR: RX and error flags.
        if ((uart_status & kUsartRxErrors)!=0U) {
            if ((uart_status & kUsartRxReady)!=0U)
                (void)read_register(kUsart2 + 0x24U);
            write_register(kUsart2 + 0x20U,kUsartRxErrors); // USART_ICR: clear RX error flags.
            command_parser.discard_line();
#if M55_ENABLE_MOTOR_OUTPUT
            bench_console.discard_line();
            sweep_active = false;
#endif
            (void)executor.disable();
            (void)uart_queue_debug("ERR UART RX");
            // ISR bits: 1 parity, 2 framing, 4 noise, 8 overrun (loop too slow for the byte rate).
            (void)uart_queue_debug_u32("UART_ISR", uart_status & kUsartRxErrors);
        } else if ((uart_status & kUsartRxReady)!=0U) {
            const char rx_char = static_cast<char>(read_register(kUsart2 + 0x24U)&0xFFU);
#if M55_ENABLE_MOTOR_OUTPUT
            const bool bench_busy =
                executor.output_command_state() == app::MotorOutputCommandState::ActiveCommanded ||
                sweep_active;
            const target::BenchLineResult bench_result = bench_console.feed(rx_char, bench_busy);
#else
            const target::BenchLineResult bench_result = target::BenchLineResult::NotBench;
#endif
            const auto command=command_parser.feed(rx_char);
            if (bench_result != target::BenchLineResult::None &&
                bench_result != target::BenchLineResult::NotBench) {
                // A bench line (CONFIG / SET ... / DEFAULTS). The basic parser sees these as
                // unknown lines, so its result is ignored here.
#if M55_ENABLE_MOTOR_OUTPUT
                switch (bench_result) {
                case target::BenchLineResult::Config: print_bench_config(); break;
                case target::BenchLineResult::Changed: (void)uart_queue_debug("OK"); break;
                case target::BenchLineResult::Defaults:
                    (void)uart_queue_debug("OK DEFAULTS");
                    print_bench_config();
                    break;
                case target::BenchLineResult::Busy:
                    (void)uart_queue_debug("ERR BUSY: STOP FIRST");
                    break;
                default: (void)uart_queue_debug("ERR VALUE"); break;
                }
#endif
            } else
            switch (command) {
            case communication::MotorCommand::Start:
                // Receive a real request; never substitute UART input for
                // qualified hardware authorization. No automatic retry.
                if (M55_ENABLE_MOTOR_OUTPUT == 0) {
                    // The single CMake build flag excludes active PWM execution.
                    (void)executor.disable();
                    (void)uart_queue_debug("START BLOCKED: OUTPUT BUILD DISABLED");
                } else if (!initialization_ok || !executor_table_configured ||
                    !executor_pwm_configured ||
                    !operator_authorized || !hardware_ready || !sensors_ready) {
                    (void)executor.disable();
                    (void)uart_queue_debug("START BLOCKED: NOT QUALIFIED");
                    (void)uart_queue_debug_u32("INIT_FAIL_MASK", pwm_output.initialization_failures());
                } else {
#if M55_ENABLE_MOTOR_OUTPUT
                    // Latch the settings for this run. configure_commutation()/set_pwm()
                    // disarm the gate, so they run before arm_motor_run() below.
                    const target::BenchSettings run_settings = bench_console.settings();
                    const mc::CommutationTable& selected_table =
                        run_settings.reverse ? bench_reverse_table : bench_forward_table;
                    const mc::PwmSettings run_pwm{
                        target::kTim1PwmFrequencyHz,
                        static_cast<float>(run_settings.duty_percent) / 100.0F};
                    (void)executor.disable();
                    if (!executor.configure_commutation(selected_table) ||
                        !executor.set_pwm(run_pwm)) {
                        (void)uart_queue_debug("START REJECTED: BAD CONFIG OR FAULT LATCHED");
                        (void)uart_queue_debug_u32("FAULT_MASK", drive.fault_mask());
                    } else if (run_settings.mode != target::BenchMode::Run) {
                        if (drive.has_fault() || fault_input.hardware_trip_active()) {
                            (void)uart_queue_debug("SWEEP REJECTED: FAULT OR BREAK");
                            (void)uart_queue_debug_u32("FAULT_MASK", drive.fault_mask());
                        } else {
                            sweep_settings = run_pwm;
                            sweep_table = &selected_table;
                            sweep_hold = run_settings.mode == target::BenchMode::Hold;
                            sweep_hold_index = run_settings.hold_index;
                            sweep_total_steps = sweep_hold ? 6U : 12U;
                            sweep_step_us =
                                static_cast<std::uint64_t>(run_settings.step_ms) * 1000U;
                            sweep_step = 0U;
                            sweep_next_us = now_us;
                            sweep_active = true;
                            {
                                std::uint32_t idle[3] = {0U, 0U, 0U};
                                const bool ok = adc_means(idle);
                                const SweepReportLine idle_lines[] = {
                                    {"ADC_OK", ok ? 1U : 0U},
                                    {"ADC_IDLE_CH1_PA0", idle[0]},
                                    {"ADC_IDLE_CH7_PC1", idle[1]},
                                    {"ADC_IDLE_CH6_PC0", idle[2]}};
                                for (const SweepReportLine& line : idle_lines) {
                                    if (sweep_report_tail - sweep_report_head < 32U) {
                                        sweep_report[sweep_report_tail % 32U] = line;
                                        ++sweep_report_tail;
                                    }
                                }
                            }
                            (void)uart_queue_debug("SWEEP STARTED");
                        }
                    } else {
                        // STOP/disable clears the executor's "fresh Hall sample" flag and the
                        // Hall pins do not change while the rotor is parked, so refresh it
                        // from the live Hall inputs before every start.
                        executor.sample_hall(stm32g474re_hall_gpio_read_raw());
                        if (!executor.arm_motor_run(qualified_prerequisites) ||
                            !executor.start(operator_authorized,hardware_ready,sensors_ready)) {
                            (void)executor.disable();
                            // Typical causes: invalid Hall code (000/111, cable), latched
                            // fault (reset the board), or BREAK/BIF asserted.
                            (void)uart_queue_debug("START REJECTED");
                            // FAULT_MASK: 4 Hall invalid/illegal, 16 BREAK/hardware trip,
                            // 32 output failure, 64 Hall stale. BIF: TIM1_SR break flag.
                            (void)uart_queue_debug_u32("FAULT_MASK", drive.fault_mask());
                            (void)uart_queue_debug_u32("BIF", (read_register(kTim1+0x10U)>>7U)&1U);
                            (void)uart_queue_debug_u32("HALL_NOW", stm32g474re_hall_gpio_read_raw());
                            (void)uart_queue_debug_u32("APPLY_FAIL", pwm_output.apply_failure());
                            (void)uart_queue_debug_u32("BDTR", pwm_output.apply_failure_bdtr());
                            (void)uart_queue_debug_u32("TIM1_SR", pwm_output.apply_failure_sr());
                            (void)uart_queue_debug_u32("PA6", (read_register(kGpioA+0x10U)>>6U)&1U);
                        } else {
                            bench_max_run_us =
                                static_cast<std::uint64_t>(run_settings.max_run_ms) * 1000U;
                            bench_stale_us =
                                static_cast<std::uint64_t>(run_settings.stale_ms) * 1000U;
                            bench_run_start_us = now_us;
                            bench_last_hall_change_us = now_us;
                            (void)uart_queue_debug("START ACCEPTED");
                        }
                    }
#endif
                }
                break;
            case communication::MotorCommand::Stop:
#if M55_ENABLE_MOTOR_OUTPUT
                sweep_active = false;
#endif
                (void)uart_queue_debug(executor.disable() ? "STOP COMMANDED" : "STOP FAILED");
                break;
            case communication::MotorCommand::Status:
                (void)uart_queue_debug_u32("OUTPUT_BUILD_ENABLED",M55_ENABLE_MOTOR_OUTPUT);
                (void)uart_queue_debug_u32("ARMED",drive.motor_run_armed()?1U:0U);
                (void)uart_queue_debug_u32("FAULT",drive.has_fault()?1U:0U);
                (void)uart_queue_debug_u32("FAULT_MASK",drive.fault_mask());
                (void)uart_queue_debug_u32("BIF",(read_register(kTim1+0x10U)>>7U)&1U);
                (void)uart_queue_debug_u32("HALL_ERR",hall_decoder.snapshot().error_count);
                (void)uart_queue_debug_u32("HALL",hall_decoder.snapshot().state);
                (void)uart_queue_debug_u32("MOE",(read_register(kTim1+0x44U)>>15U)&1U);
                (void)uart_queue_debug_u32("ADC_RAW_VALID",latest_raw.valid?1U:0U);
                (void)uart_queue_debug_u32("ADC_FRAMES",adc_frames);
                (void)uart_queue_debug_u32("INIT_FAIL_MASK",pwm_output.initialization_failures());
                break;
            case communication::MotorCommand::Invalid:
                (void)executor.disable();
                (void)uart_queue_debug("ERR COMMAND");
                break;
            case communication::MotorCommand::None: break;
            }
        }
#if M55_ENABLE_MOTOR_OUTPUT
        if (sweep_report_head != sweep_report_tail) {
            const SweepReportLine& line = sweep_report[sweep_report_head % 32U];
            if (uart_queue_debug_u32(line.label, line.value)) {
                ++sweep_report_head;
            }
        }
        if (sweep_active) {
            if (fault_input.hardware_trip_active()) {
                sweep_active = false;
                (void)pwm_output.force_disabled();
                (void)uart_queue_debug("SWEEP ABORT: BREAK/HW TRIP");
            } else if (now_us >= sweep_next_us) {
                if (sweep_step > 0U) {
                    (void)uart_queue_debug_u32("HALL_AFTER", stm32g474re_hall_gpio_read_raw());
                }
                if (sweep_step >= sweep_total_steps) {
                    sweep_active = false;
                    (void)pwm_output.force_disabled();
                    (void)uart_queue_debug("SWEEP DONE: OUTPUT OFF");
                } else {
                    const std::size_t index = sweep_hold ? sweep_hold_index : (sweep_step % 6U);
                    (void)uart_queue_debug_u32("SWEEP_PATTERN_FOR_HALL",
                        mc::profiles::DB42S03HallProfile::observed_sequence[index]);
                    if (!pwm_output.apply(
                            sweep_table->forward[index],
                            sweep_settings)) {
                        sweep_active = false;
                        (void)pwm_output.force_disabled();
                        (void)uart_queue_debug_u32("SWEEP ABORT APPLY_FAIL", pwm_output.apply_failure());
                    } else {
                        // Sample the real pad levels (GPIO IDR is readable in AF mode): counts of
                        // "high" out of 2000 reads is roughly the pad duty. Also report registers.
                        std::uint32_t high_pa7 = 0U, high_pa8 = 0U, high_pa9 = 0U, high_pa10 = 0U;
                        std::uint32_t high_pb0 = 0U, high_pb1 = 0U;
                        for (std::uint32_t sample = 0U; sample < 2000U; ++sample) {
                            const std::uint32_t port_a = read_register(kGpioA + 0x10U);
                            const std::uint32_t port_b = read_register(0x48000400U + 0x10U) /* GPIOB_IDR */;
                            high_pa7 += (port_a >> 7U) & 1U;
                            high_pa8 += (port_a >> 8U) & 1U;
                            high_pa9 += (port_a >> 9U) & 1U;
                            high_pa10 += (port_a >> 10U) & 1U;
                            high_pb0 += (port_b >> 0U) & 1U;
                            high_pb1 += (port_b >> 1U) & 1U;
                        }
                        std::uint32_t run[3] = {0U, 0U, 0U};
                        (void)adc_means(run);
                        const SweepReportLine lines[] = {
                            {"ADC_RUN_CH1_PA0", run[0]},
                            {"ADC_RUN_CH7_PC1", run[1]},
                            {"ADC_RUN_CH6_PC0", run[2]},
                            {"PAD_HIGH_OF_2000_PA8_U_HIN", high_pa8},
                            {"PAD_HIGH_OF_2000_PA7_U_LIN", high_pa7},
                            {"PAD_HIGH_OF_2000_PA9_V_HIN", high_pa9},
                            {"PAD_HIGH_OF_2000_PB0_V_LIN", high_pb0},
                            {"PAD_HIGH_OF_2000_PA10_W_HIN", high_pa10},
                            {"PAD_HIGH_OF_2000_PB1_W_LIN", high_pb1},
                            {"TIM1_CCER", read_register(kTim1 + 0x20U)},
                            {"TIM1_BDTR", read_register(kTim1 + 0x44U)},
                            {"TIM1_CCR1", read_register(kTim1 + 0x34U)},
                            {"TIM1_CCR2", read_register(kTim1 + 0x38U)},
                            {"TIM1_CCR3", read_register(kTim1 + 0x3CU)}};
                        for (const SweepReportLine& line : lines) {
                            if (sweep_report_tail - sweep_report_head < 32U) {
                                sweep_report[sweep_report_tail % 32U] = line;
                                ++sweep_report_tail;
                            }
                        }
                        ++sweep_step;
                        sweep_next_us = now_us + sweep_step_us;
                    }
                }
            }
        }
#endif
#if M55_ENABLE_MOTOR_OUTPUT
        // Bench run monitor: bounded run time and stale-Hall (stall / lost feedback) stop.
        if (executor.output_command_state() == app::MotorOutputCommandState::ActiveCommanded) {
            if (now_us - bench_last_rpm_report_us >= 500000U) {
                bench_last_rpm_report_us = now_us;
                const auto run_speed = speed_tracker.estimate(now_us);
                const float run_rpm = run_speed.rpm < 0.0F ? -run_speed.rpm : run_speed.rpm;
                (void)uart_queue_debug_u32("RUN_RPM_ABS",
                    run_speed.valid ? static_cast<std::uint32_t>(run_rpm) : 0U);
            }
            if (now_us - bench_run_start_us >= bench_max_run_us) {
                (void)executor.disable();
                (void)uart_queue_debug("RUN TIME LIMIT: STOPPED");
            } else if (now_us - bench_last_hall_change_us >= bench_stale_us) {
                executor.report_fault(app::Fault::FeedbackStale);
                (void)uart_queue_debug("FAULT HALL STALE: STOPPED (reset board to clear)");
            }
        }
#endif
        if (adc_ready) {
            const auto frame=adc_observation.poll(now_us);
            if (frame.valid) { latest_raw=frame; ++adc_frames; adc_stats.add(frame); }
        }
        // Never keep advertising the last ADC frame as live after a failed/stale acquisition.
        if (adc_observation.failed() || latest_raw.timestamp_us>now_us ||
            now_us-latest_raw.timestamp_us>=kRawObservationMaxAgeUs) {
            latest_raw.valid=false;
        }
        const auto speed_estimate=speed_tracker.estimate(now_us);
        // Preview only: no requested rotation and no PWM application from this loop.
        const auto feedback=feedback_preview.update(0.0F,speed_estimate,latest_raw,now_us);
        heartbeat_tick();
        uart_transmit_task();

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
        const mc::HallSnapshot hall_snapshot = hall_decoder.snapshot();
        observation.hall_gpio_enabled =
            M55_ENABLE_HALL_GPIO != 0 ? 1U : 0U;
        observation.hall_state = hall_snapshot.state;
        observation.hall_valid = hall_snapshot.valid ? 1U : 0U;
        observation.hall_transition_count = hall_snapshot.transition_count;
        observation.hall_direction =
            static_cast<std::uint32_t>(hall_snapshot.direction);
        observation.hall_error_count = hall_snapshot.error_count;
        observation.hall_telemetry_dropped_frames =
            hall_telemetry.dropped_frames();
        observation.heartbeat_count = heartbeat_count;
        observation.heartbeat_report_drops = heartbeat_report_drops;
        observation.debug_report_drops = debug_report_drops;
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
            observation.tim1_af1 != target::kTim1Af1Expected ||
            observation.tim1_af2 != 0U ||
            ((observation.gpioa_moder >> 12U) & 3U) != 2U ||
            ((observation.gpioa_afrl >> 24U) & 0xFFU) != 0x66U) {
            observation.timer_register_mismatch_latched = 1U;
        }

        observation.adc_observation_ready=adc_ready?1U:0U;
        observation.adc_observation_failed=adc_observation.failed()?1U:0U;
        observation.adc_frames=adc_frames;
        observation.adc_u_raw=latest_raw.code[0];
        observation.adc_v_raw=latest_raw.code[1];
        observation.adc_w_raw=latest_raw.code[2];
        observation.speed_observation_valid=speed_estimate.valid?1U:0U;
        observation.observed_rpm=speed_estimate.rpm;
        observation.feedback_preview_status=static_cast<std::uint32_t>(feedback.status);
        observation.preview_current_a=feedback.current_request_a;
        observation.preview_duty=feedback.planned_duty;
        observation.adc_raw_valid=latest_raw.valid?1U:0U;
        observation.adc_pwm_synchronized=latest_raw.pwm_synchronized?1U:0U;
        // Saturate invalid age at UINT32_MAX rather than overflowing the debugger field.
        observation.adc_sample_age_us=latest_raw.valid
            ? static_cast<std::uint32_t>(now_us-latest_raw.timestamp_us) : UINT32_MAX;
        observation.tim1_init_failure_mask=pwm_output.initialization_failures();
        // PA6 GPIO IDR bit 6 is the sampled pin level, not the latched TIM1 BIF.
        observation.bkin_pa6_level=(observation.gpioa_idr >> 6U) & 1U;
        observation.hall_mapping_valid=hall_decoder.mapping_valid()?1U:0U;
        observation.adc_init_attempted=adc_init_attempted?1U:0U;
        observation.installed_current_sense_topology =
            static_cast<std::uint32_t>(app::CurrentSenseTopology::SingleShunt);
        observation.current_feedback_qualified = sensors_ready ? 1U : 0U;
        observation.adc_stats_count=adc_stats.count;
        for (unsigned i=0;i<3;++i) {
            observation.adc_min[i]=adc_stats.minimum[i];
            observation.adc_max[i]=adc_stats.maximum[i];
        }
        observation.adc_max_frame_interval_us=adc_stats.max_frame_interval_us;
        observation.adc_stats_timing_invalid=adc_stats.timing_invalid?1U:0U;
        observation.break_trace_valid=break_trace.valid;
        observation.break_af1_reset=break_trace.af1_reset;
        observation.break_af1_configured=break_trace.af1_configured;
        observation.break_sr_before_enable=break_trace.sr_before_enable;
        observation.break_sr_after_enable=break_trace.sr_after_enable;
        observation.break_sr_after_counter=break_trace.sr_after_counter;
        observation.break_pa6_before_enable=break_trace.pa6_before_enable;
        observation.break_pa6_after_enable=break_trace.pa6_after_enable;
        observation.phase_gpio_analog_mode=pwm_output.phase_gpio_analog_mode()?1U:0U;
#if !M55_ENABLE_MOTOR_OUTPUT
        if (observation.phase_gpio_analog_mode != 1U) {
            observation.timer_register_mismatch_latched=1U;
        }
#endif
        observation.idle_adc_burst_status=idle_burst.status;
        observation.idle_adc_burst_restored=idle_burst.restored;
        observation.idle_adc_burst_count=idle_burst.stats.count;
        observation.idle_adc_burst_min=idle_burst.stats.minimum;
        observation.idle_adc_burst_max=idle_burst.stats.maximum;
        observation.idle_adc_burst_mean=idle_burst.stats.mean_code();
        observation.idle_adc_burst_min_cycles=idle_burst.stats.min_interval;
        observation.idle_adc_burst_max_cycles=idle_burst.stats.max_interval;
        observation.idle_adc_burst_interval_errors=idle_burst.stats.interval_errors;
        observation.idle_adc_burst_cfgr=idle_burst.adc_cfgr;
        observation.idle_adc_burst_tim1_cr2=idle_burst.tim1_cr2;
        ++observation.samples;
        __asm volatile("nop");
    }
}
