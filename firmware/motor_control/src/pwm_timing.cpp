#include "motor_control/pwm_timing.hpp"
#include <limits>
namespace mc {
std::optional<PwmTiming> plan_pwm(std::uint32_t clock,std::uint32_t frequency) noexcept
{
    if(!clock || !frequency || frequency>clock || clock%frequency) return std::nullopt;
    const auto ticks=clock/frequency;
    // Exact integer frequency only; bounded abstract 16-bit counter and divider.
    for(std::uint32_t d=1;d<=65536U;++d) {
        if(ticks%d==0 && ticks/d>=2 && ticks/d<=65536U)
            return PwmTiming{clock,frequency,d,ticks/d};
    }
    return std::nullopt;
}
std::optional<std::uint32_t> compare_counts(const PwmTiming& t,unsigned duty) noexcept
{
    if(!t.clock_hz || !t.frequency_hz || !t.divider || t.divider>65536U ||
       t.period_counts<2 || t.period_counts>65536U || duty>1000 ||
       static_cast<std::uint64_t>(t.frequency_hz)*t.divider*t.period_counts!=t.clock_hz)
        return std::nullopt;
    return static_cast<std::uint32_t>((static_cast<std::uint64_t>(t.period_counts)*duty+500U)/1000U);
}
std::optional<std::uint32_t> blanking_ticks(std::uint32_t clock,std::uint32_t ns) noexcept
{
    if(!clock || !ns) return std::nullopt;
    const auto product=static_cast<std::uint64_t>(clock)*ns;
    const auto ticks=product/1000000000U+(product%1000000000U!=0);
    if(ticks>std::numeric_limits<std::uint32_t>::max()) return std::nullopt;
    return static_cast<std::uint32_t>(ticks);
}
}
