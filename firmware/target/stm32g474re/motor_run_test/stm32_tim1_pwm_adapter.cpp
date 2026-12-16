#include "stm32_tim1_pwm_adapter.hpp"

#include <array>
#include <cstdint>

#if !defined(M55_ENABLE_MOTOR_OUTPUT)
#error "M55_ENABLE_MOTOR_OUTPUT must be supplied by motor_run_test/CMakeLists.txt"
#endif
static_assert(M55_ENABLE_MOTOR_OUTPUT == 0 || M55_ENABLE_MOTOR_OUTPUT == 1,
              "Motor output build flag must be 0 or 1");

namespace {

volatile std::uint32_t& reg(std::uintptr_t address) noexcept
{
    return *reinterpret_cast<volatile std::uint32_t*>(address);
}

std::uint32_t read(std::uintptr_t address) noexcept
{
    return *reinterpret_cast<volatile const std::uint32_t*>(address);
}

constexpr std::uintptr_t kRcc = 0x40021000U;
constexpr std::uintptr_t kGpioA = 0x48000000U;
constexpr std::uintptr_t kGpioB = 0x48000400U;
constexpr std::uintptr_t kTim1 = 0x40012C00U;
constexpr std::uintptr_t kTim1Af1Offset = 0x60U; // TIM1 alternate function register 1
constexpr std::uintptr_t kTim1Af2Offset = 0x64U; // TIM1 alternate function register 2

constexpr std::uint32_t kRccHsion = 1U << 8U;
constexpr std::uint32_t kRccHsirdy = 1U << 10U;
constexpr std::uint32_t kRccPllon = 1U << 24U;
constexpr std::uint32_t kRccPllrdy = 1U << 25U;
constexpr std::uint32_t kRccTim1en = 1U << 11U;
constexpr std::uint32_t kRccGpioaen = 1U << 0U;
constexpr std::uint32_t kRccGpioben = 1U << 1U;
constexpr std::uint32_t kTim1Cen = 1U << 0U;
constexpr std::uint32_t kTim1Arpe = 1U << 7U;
constexpr std::uint32_t kTim1Moe = 1U << 15U;
constexpr std::uint32_t kTim1Aoe = 1U << 14U;
constexpr std::uint32_t kTim1Bkp = 1U << 13U;
constexpr std::uint32_t kTim1Bke = 1U << 12U;
constexpr std::uint32_t kTim1Ossr = 1U << 11U;
constexpr std::uint32_t kTim1Ossi = 1U << 10U;
constexpr std::uint32_t kTim1Bif = 1U << 7U;
constexpr std::uint32_t kTim1DeadtimeMask = 0xFFU;
constexpr std::uint32_t kTim1Deadtime = target::kTim1DeadtimeDtg;
constexpr std::uint32_t kTim1BdtrIdleConfig =
    kTim1Ossi | kTim1Ossr | kTim1Bke | kTim1Deadtime;
constexpr std::uint32_t kTim1BreakConfigMask =
    kTim1Moe | kTim1Aoe | kTim1Bkp | kTim1Bke | kTim1Ossr | kTim1Ossi |
    kTim1DeadtimeMask;
constexpr std::uint32_t kTim1OffState = (1U << 9U) | (1U << 11U) | (1U << 13U);

constexpr std::uint32_t kGpioaHin = (1U << 8U) | (1U << 9U) | (1U << 10U);
constexpr std::uint32_t kGpioaLin = 1U << 7U;
constexpr std::uint32_t kGpiobLin = (1U << 0U) | (1U << 1U);
constexpr std::uint32_t kPhaseA = kGpioaHin | kGpioaLin;
constexpr std::uint32_t kPhaseB = kGpiobLin;
constexpr std::uint32_t kBkinPin = 1U << 6U;

#if M55_ENABLE_MOTOR_OUTPUT
#if !defined(M55_BENCH_MAX_DUTY_PERCENT)
#error "M55_BENCH_MAX_DUTY_PERCENT must be supplied by motor_run_test/CMakeLists.txt"
#endif
static_assert(M55_BENCH_MAX_DUTY_PERCENT >= 1 && M55_BENCH_MAX_DUTY_PERCENT <= 20,
              "Bench duty ceiling must be 1..20 percent");
constexpr std::uint32_t kComplementaryActiveLow =
    (1U << 3U) | (1U << 7U) | (1U << 11U);
constexpr std::uint32_t kCcmrModeMask = (7U << 4U) | (1U << 3U);
constexpr std::uint32_t kCcmrPwm1 = (6U << 4U) | (1U << 3U);
constexpr std::uint32_t kCcmrForcedInactive = (4U << 4U) | (1U << 3U);
// Adapter-level hard cap equals the build-time duty ceiling; nothing higher is accepted,
// whatever the runtime SET DUTY value is.
constexpr std::uint32_t kMaxAlignmentDutyPercent = M55_BENCH_MAX_DUTY_PERCENT;
#endif

#if M55_ENABLE_MOTOR_OUTPUT
enum class PhaseRole : std::uint8_t {
    HighSide,
    LowSide,
    Floating,
    Invalid
};

PhaseRole phase_role(mc::PhaseInputs input) noexcept
{
    if (input.hin && input.lin) {
        return PhaseRole::HighSide;
    }
    if (!input.hin && !input.lin) {
        return PhaseRole::LowSide;
    }
    if (!input.hin && input.lin) {
        return PhaseRole::Floating;
    }
    return PhaseRole::Invalid;
}

bool get_phase_roles(const mc::GatePattern& pattern,
                     std::array<PhaseRole, 3U>& roles) noexcept
{
    roles = {{phase_role(pattern.u), phase_role(pattern.v), phase_role(pattern.w)}};
    unsigned high_sides = 0U;
    unsigned low_sides = 0U;
    unsigned floating = 0U;
    for (PhaseRole role : roles) {
        switch (role) {
        case PhaseRole::HighSide:
            ++high_sides;
            break;
        case PhaseRole::LowSide:
            ++low_sides;
            break;
        case PhaseRole::Floating:
            ++floating;
            break;
        case PhaseRole::Invalid:
            return false;
        }
    }
    return high_sides == 1U && low_sides == 1U && floating == 1U;
}
#endif

bool wait_for_mask(std::uintptr_t address, std::uint32_t mask,
                   std::uint32_t expected) noexcept
{
    std::uint32_t timeout = 1'000'000U;
    while ((read(address) & mask) != expected && timeout != 0U) {
        --timeout;
    }
    return timeout != 0U;
}

bool select_hsi16() noexcept
{
    reg(kRcc) |= kRccHsion;
    if (!wait_for_mask(kRcc, kRccHsirdy, kRccHsirdy)) {
        return false;
    }

    constexpr std::uint32_t kClockDividers =
        (15U << 4U) | (7U << 8U) | (7U << 11U);
    reg(kRcc + 0x04U) &= ~((3U << 0U) | kClockDividers);
    if (!wait_for_mask(kRcc + 0x04U, 3U << 2U, 0U)) {
        return false;
    }

    reg(kRcc) &= ~kRccPllon;
    return wait_for_mask(kRcc, kRccPllrdy, 0U);
}

void set_gpio_mode(std::uintptr_t base, std::uint32_t pin_mask,
                   std::uint32_t mode) noexcept
{
    std::uint32_t field_mask = 0U;
    std::uint32_t field_value = 0U;
    for (std::uint32_t pin = 0U; pin < 16U; ++pin) {
        if ((pin_mask & (1U << pin)) != 0U) {
            const std::uint32_t shift = pin * 2U;
            field_mask |= 3U << shift;
            field_value |= mode << shift;
        }
    }
    reg(base) = (read(base) & ~field_mask) | field_value;
}

void set_gpio_af(std::uintptr_t base, std::uint32_t pin,
                 std::uint32_t alternate_function) noexcept
{
    const std::uintptr_t afr = base + (pin < 8U ? 0x20U : 0x24U);
    const std::uint32_t local_pin = pin < 8U ? pin : pin - 8U;
    const std::uint32_t shift = local_pin * 4U;
    const std::uint32_t mask = 15U << shift;
    reg(afr) = (read(afr) & ~mask) | (alternate_function << shift);
}

void configure_gpio() noexcept
{
    reg(kRcc + 0x4CU) |= kRccGpioaen | kRccGpioben;
    (void)read(kRcc + 0x4CU);

    reg(kGpioA + 0x18U) = (kGpioaHin << 16U) | kGpioaLin;
    reg(kGpioB + 0x18U) = kGpiobLin;
    reg(kGpioA + 0x04U) &= ~(kPhaseA | kBkinPin);
    reg(kGpioB + 0x04U) &= ~kPhaseB;

    const std::uint32_t gpioa_config = kPhaseA | kBkinPin;
    const std::uint32_t gpiob_config = kPhaseB;
    for (std::uint32_t pin = 0U; pin < 16U; ++pin) {
        const std::uint32_t shift = pin * 2U;
        if ((gpioa_config & (1U << pin)) != 0U) {
            reg(kGpioA + 0x08U) &= ~(3U << shift);
            reg(kGpioA + 0x0CU) &= ~(3U << shift);
        }
        if ((gpiob_config & (1U << pin)) != 0U) {
            reg(kGpioB + 0x08U) &= ~(3U << shift);
            reg(kGpioB + 0x0CU) &= ~(3U << shift);
        }
    }

    constexpr std::array<std::uint32_t, 5U> gpioa_pins{{6U, 7U, 8U, 9U, 10U}};
    for (std::uint32_t pin : gpioa_pins) {
        set_gpio_af(kGpioA, pin, 6U);
    }
    constexpr std::array<std::uint32_t, 2U> gpiob_pins{{0U, 1U}};
    for (std::uint32_t pin : gpiob_pins) {
        set_gpio_af(kGpioB, pin, 6U);
    }
    set_gpio_mode(kGpioA, kBkinPin, 2U);
    set_gpio_mode(kGpioA, kPhaseA, 3U);
    set_gpio_mode(kGpioB, kPhaseB, 3U);
}

#if M55_ENABLE_MOTOR_OUTPUT
void activate_phase_gpio() noexcept
{
    set_gpio_mode(kGpioA, kPhaseA, 2U);
    set_gpio_mode(kGpioB, kPhaseB, 2U);
}
#endif

bool bkin_gpio_route_matches() noexcept
{
    const std::uint32_t gpioa_moder = read(kGpioA);
    const std::uint32_t gpioa_afrl = read(kGpioA + 0x20U);
    return ((gpioa_moder >> 12U) & 3U) == 2U &&
           ((gpioa_afrl >> 24U) & 0xFU) == 6U;
}

bool gpio_routes_match(std::uint32_t phase_mode) noexcept
{
    const std::uint32_t gpioa_moder = read(kGpioA);
    const std::uint32_t gpioa_afrl = read(kGpioA + 0x20U);
    const std::uint32_t gpioa_afrh = read(kGpioA + 0x24U);
    const std::uint32_t gpiob_moder = read(kGpioB);
    const std::uint32_t gpiob_afrl = read(kGpioB + 0x20U);
    const std::uint32_t gpioa_mode_mask =
        (3U << 12U) | (3U << 14U) | (3U << 16U) |
        (3U << 18U) | (3U << 20U);
    // PA6 remains alternate function for BREAK. Phase pins use the requested
    // mode (analog for output-disabled diagnostics).
    const std::uint32_t gpioa_mode_expected =
        (2U << 12U) | (phase_mode << 14U) | (phase_mode << 16U) |
        (phase_mode << 18U) | (phase_mode << 20U);
    const std::uint32_t gpiob_mode_mask = (3U << 0U) | (3U << 2U);
    const std::uint32_t gpiob_mode_expected = (phase_mode << 0U) | (phase_mode << 2U);

    return (gpioa_moder & gpioa_mode_mask) == gpioa_mode_expected &&
           (gpiob_moder & gpiob_mode_mask) == gpiob_mode_expected &&
           ((gpioa_afrl >> 24U) & 0xFFU) == 0x66U &&
           (gpioa_afrh & 0x0FFFU) == 0x0666U &&
           (gpiob_afrl & 0x00FFU) == 0x0066U;
}

#if M55_ENABLE_MOTOR_OUTPUT
void set_channel_mode(std::uint32_t channel, std::uint32_t mode) noexcept
{
    const std::uintptr_t offset = channel < 3U ? 0x18U : 0x1CU;
    const std::uint32_t shift = ((channel - 1U) % 2U) * 8U;
    const std::uintptr_t address = kTim1 + offset;
    reg(address) = (read(address) & ~(kCcmrModeMask << shift)) |
                   (mode << shift);
}
#endif

} // namespace

namespace target {

bool Stm32Tim1PwmAdapter::initialize() noexcept
{
    initialized_ = false;
    init_failures_ = 0U;
    break_trace_ = {};
    configure_gpio();
    if (!select_hsi16()) {
        init_failures_ |= InitClockSelection;
        (void)force_disabled();
        return false;
    }

    reg(kRcc + 0x40U) |= kRccTim1en;
    (void)read(kRcc + 0x40U);
    reg(kRcc + 0x40U) &= ~kRccTim1en;
    reg(kRcc + 0x60U) |= kRccTim1en;
    (void)read(kRcc + 0x60U);

    // TIM1_AF1 reset readback after peripheral reset/clock enable.
    constexpr std::uintptr_t kSrOffset = 0x10U;
    constexpr std::uintptr_t kIdrOffset = 0x10U;
    break_trace_.af1_reset = read(kTim1 + kTim1Af1Offset);
    reg(kTim1) = 0U;
    reg(kTim1 + 0x04U) = kTim1OffState;
    reg(kTim1 + 0x08U) = 0U;
    reg(kTim1 + 0x0CU) = 0U;
    reg(kTim1 + 0x18U) = 0x6868U;
    reg(kTim1 + 0x1CU) = 0x0068U;
    reg(kTim1 + 0x20U) = 0U;
    reg(kTim1 + 0x24U) = 0U;
    reg(kTim1 + 0x28U) = kTim1Prescaler;
    reg(kTim1 + 0x2CU) = kTim1AutoReload;
    reg(kTim1 + 0x30U) = 0U;
    reg(kTim1 + 0x34U) = 0U;
    reg(kTim1 + 0x38U) = 0U;
    reg(kTim1 + 0x3CU) = 0U;
    // TIM1_AF1.BKINE: retain the external BREAK route. Disabling this route
    // is inconsistent with the active-low BREAK configuration in BDTR.
    reg(kTim1 + kTim1Af1Offset) = kTim1Af1Expected;
    // TIM1_AF2: unchanged legacy configuration; BREAK2 is not qualified.
    reg(kTim1 + kTim1Af2Offset) = 0U;

    reg(kTim1 + 0x44U) =
        kTim1Ossi | kTim1Ossr | kTim1Deadtime;
    reg(kTim1 + 0x14U) = 1U;
    reg(kTim1 + 0x10U) = 0U;
    reg(kTim1 + 0x20U) = 0x0DDDU;
    // Read back the configured external BREAK route; SR reads are non-destructive.
    // No fault flag is cleared after the BREAK circuit is enabled.
    break_trace_.af1_configured = read(kTim1 + kTim1Af1Offset);
    break_trace_.sr_before_enable = read(kTim1 + kSrOffset);
    break_trace_.pa6_before_enable = (read(kGpioA + kIdrOffset) & kBkinPin) != 0U;
    reg(kTim1 + 0x44U) = kTim1BdtrIdleConfig;
    break_trace_.sr_after_enable = read(kTim1 + kSrOffset);
    break_trace_.pa6_after_enable = (read(kGpioA + kIdrOffset) & kBkinPin) != 0U;
    reg(kTim1) = kTim1Arpe | kTim1Cen;
    break_trace_.sr_after_counter = read(kTim1 + kSrOffset);
    break_trace_.valid = 1U;

    const std::uint32_t expected_bdtr = kTim1BdtrIdleConfig;
    const bool clock_matches =
        (read(kRcc) & (kRccHsirdy | kRccPllon)) == kRccHsirdy &&
        (read(kRcc + 0x04U) & ((3U << 2U) | (7U << 11U))) == 0U;
    const bool timer_matches =
        read(kTim1) == (kTim1Arpe | kTim1Cen) &&
        read(kTim1 + 0x20U) == 0x0DDDU &&
        read(kTim1 + 0x28U) == kTim1Prescaler &&
        read(kTim1 + 0x2CU) == kTim1AutoReload &&
        read(kTim1 + kTim1Af1Offset) == kTim1Af1Expected &&
        read(kTim1 + kTim1Af2Offset) == 0U &&
        (read(kTim1 + 0x44U) & kTim1BreakConfigMask) == expected_bdtr &&
        (read(kTim1 + 0x44U) & kTim1Moe) == 0U;

    // Record each failed prerequisite independently; never clear a BREAK fault
    // just to make initialization succeed.
    if (!clock_matches) init_failures_ |= InitClockReadback;
    if (!timer_matches) init_failures_ |= InitTimerReadback;
    if (!bkin_gpio_route_matches()) init_failures_ |= InitBreakGpioRoute;
    if ((read(kTim1 + 0x10U) & kTim1Bif) != 0U)
        init_failures_ |= InitBreakLatched;
    if (init_failures_ != 0U) {
        (void)force_disabled();
        return false;
    }

#if M55_ENABLE_MOTOR_OUTPUT
    activate_phase_gpio();
    initialized_ = gpio_routes_match(2U);
#else
    // Diagnostic-only: never connect timer channels to phase GPIO pins.
    // Analog mode is not proof of safe external driver input voltage.
    initialized_ = gpio_routes_match(3U);
#endif
    if (!initialized_) {
        init_failures_ |= InitPhaseGpioRoute;
        (void)force_disabled();
    }
    return initialized_;
}

bool Stm32Tim1PwmAdapter::phase_gpio_analog_mode() const noexcept
{
    // GPIOx_MODER: 11b denotes analog mode. PA7/8/9/10, PB0/1 only.
    constexpr std::uint32_t phase_a_mode_mask =
        (3U << 14U) | (3U << 16U) | (3U << 18U) | (3U << 20U);
    constexpr std::uint32_t phase_b_mode_mask = (3U << 0U) | (3U << 2U);
    return (read(kGpioA) & phase_a_mode_mask) == phase_a_mode_mask &&
           (read(kGpioB) & phase_b_mode_mask) == phase_b_mode_mask;
}

bool Stm32Tim1PwmAdapter::force_disabled() noexcept
{
    reg(kTim1 + 0x44U) &= ~kTim1Moe;
    reg(kTim1 + 0x34U) = 0U;
    reg(kTim1 + 0x38U) = 0U;
    reg(kTim1 + 0x3CU) = 0U;
    return (read(kTim1 + 0x44U) & kTim1Moe) == 0U;
}

void Stm32Tim1PwmAdapter::note_apply_failure(std::uint32_t code) noexcept
{
    // Snapshot before force_disabled() clears MOE, so the failing state is visible.
    apply_fail_ = code;
    apply_bdtr_ = read(kTim1 + 0x44U);
    apply_sr_ = read(kTim1 + 0x10U);
}

bool Stm32Tim1PwmAdapter::apply(const mc::GatePattern& pattern,
                                mc::PwmSettings settings) noexcept
{
#if M55_ENABLE_MOTOR_OUTPUT
    apply_fail_ = 0U; // Clear any earlier rejection so only this call's result is reported.
    if (!initialized_) {
        note_apply_failure(1U);
    } else if (settings.frequency_hz != kTim1PwmFrequencyHz) {
        note_apply_failure(2U);
    } else if (settings.duty_cycle <= 0.0F ||
               settings.duty_cycle > static_cast<float>(kMaxAlignmentDutyPercent) / 100.0F) {
        note_apply_failure(3U);
    } else if ((read(kTim1 + 0x10U) & kTim1Bif) != 0U) {
        note_apply_failure(4U);
    }
    if (apply_fail_ != 0U && (apply_fail_ <= 4U)) {
        (void)force_disabled();
        return false;
    }

    std::array<PhaseRole, 3U> roles{};
    if (!get_phase_roles(pattern, roles)) {
        note_apply_failure(5U);
        (void)force_disabled();
        return false;
    }

    const float counts =
        settings.duty_cycle * static_cast<float>(kTim1AutoReload + 1U);
    const std::uint32_t pulse = static_cast<std::uint32_t>(counts + 0.5F);
    if (pulse == 0U || pulse > kTim1AutoReload) {
        note_apply_failure(6U);
        (void)force_disabled();
        return false;
    }

    (void)force_disabled();
    std::uint32_t ccer = kComplementaryActiveLow;
    std::array<std::uint32_t, 3U> compare{{0U, 0U, 0U}};
    for (std::uint32_t index = 0U; index < roles.size(); ++index) {
        const std::uint32_t channel = index + 1U;
        if (roles[index] == PhaseRole::Floating) {
            set_channel_mode(channel, kCcmrForcedInactive);
            // Floating = both gate-driver inputs inactive (HIN low, LIN high). Enable CCxE
            // only: HIN follows the forced-inactive reference (low) and, with OSSR=1, the
            // unused complementary output is driven to its inactive level (high for the
            // active-low LIN). With CCxE and CCxNE both off the pad read LOW on hardware
            // (PB0 = 0), which turned the low-side MOSFET ON.
            ccer |= (1U << ((channel - 1U) * 4U));
            continue;
        }

        ccer |= (1U << ((channel - 1U) * 4U)) |
                (1U << (((channel - 1U) * 4U) + 2U));
        if (roles[index] == PhaseRole::HighSide) {
            set_channel_mode(channel, kCcmrPwm1);
            compare[index] = pulse;
        } else {
            set_channel_mode(channel, kCcmrForcedInactive);
        }
    }

    reg(kTim1 + 0x34U) = compare[0];
    reg(kTim1 + 0x38U) = compare[1];
    reg(kTim1 + 0x3CU) = compare[2];
    reg(kTim1 + 0x20U) = ccer;
    reg(kTim1 + 0x14U) = 1U;
    if ((read(kTim1 + 0x10U) & kTim1Bif) != 0U) {
        note_apply_failure(7U);
        (void)force_disabled();
        return false;
    }

    reg(kTim1 + 0x44U) |= kTim1Moe;
    // On hardware the MOE write was observed not to read back immediately (the next
    // read returned 0, a later one returned 1 with BIF clear). Wait a short, bounded
    // time (about 64 reads) for MOE to appear; abort at once if BREAK asserts.
    bool moe_set = false;
    for (std::uint32_t attempt = 0U; attempt < 64U; ++attempt) {
        if ((read(kTim1 + 0x10U) & kTim1Bif) != 0U) {
            note_apply_failure(9U);
            (void)force_disabled();
            return false;
        }
        if ((read(kTim1 + 0x44U) & kTim1Moe) != 0U) {
            moe_set = true;
            break;
        }
    }
    if (!moe_set) {
        note_apply_failure(8U);
        (void)force_disabled();
        return false;
    }
    apply_fail_ = 0U;
    return true;
#else
    (void)pattern;
    (void)settings;
    (void)force_disabled();
    return false;
#endif
}

bool Tim1BreakFaultInput::hardware_trip_active() const noexcept
{
    const std::uint32_t bdtr = read(kTim1 + 0x44U);
    // Treat a missing/altered external BREAK route or polarity as a fault.
    return (bdtr & (kTim1Bke | kTim1Bkp)) != kTim1Bke ||
           read(kTim1 + kTim1Af1Offset) != kTim1Af1Expected ||
           (read(kTim1 + 0x10U) & kTim1Bif) != 0U;
}

} // namespace target
