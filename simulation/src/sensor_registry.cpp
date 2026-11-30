#include "sensor_registry.hpp"
#include <cmath>

namespace app::simulation {
namespace {
bool config_valid(const SensorConfig& c) noexcept
{
    if (!c.source || !c.frame || !c.max_age || !std::isfinite(c.minimum_clearance_m))
        return false;
    switch (c.kind) {
    case SensorKind::Camera:
    case SensorKind::Lidar:
        return c.unit == SensorUnit::Metres && c.minimum_clearance_m > 0.0F;
    case SensorKind::Legacy:
        return c.unit == SensorUnit::Boolean && c.minimum_clearance_m == 0.0F;
    default: return false;
    }
}
}
bool SensorRegistry::advance(std::uint64_t now) noexcept
{
    if (last_now_ && now < *last_now_) clock_invalid_ = true;
    if (clock_invalid_) return false;
    last_now_ = now;
    return true;
}
SensorResult SensorRegistry::add(SensorConfig config) noexcept
{
    if (sealed_) return SensorResult::Sealed;
    if (!config_valid(config)) return SensorResult::InvalidConfig;
    for (std::size_t i=0;i<size_;++i)
        if (slots_[i].config.source == config.source) return SensorResult::Duplicate;
    if (size_ == capacity) return SensorResult::Full;
    slots_[size_++].config = config;
    return SensorResult::Ok;
}
SensorResult SensorRegistry::seal() noexcept
{
    if (sealed_) return SensorResult::Sealed;
    if (!size_) return SensorResult::Missing;
    sealed_ = true;
    return SensorResult::Ok;
}
SensorResult SensorRegistry::ingest(const SensorObservation& s, std::uint64_t now) noexcept
{
    if (!sealed_) return SensorResult::Missing;
    if (!advance(now)) return SensorResult::InvalidTime;
    for (std::size_t i=0;i<size_;++i) {
        auto& slot = slots_[i];
        const auto& c = slot.config;
        if (c.source != s.source) continue;
        // A bad observation never leaves the previous sample usable.
        slot.rejected = true;
        if (s.kind != c.kind || s.unit != c.unit || s.frame != c.frame)
            return SensorResult::MetadataMismatch;
        if (!s.valid || !std::isfinite(s.value) || s.value < 0.0F ||
            (c.unit == SensorUnit::Boolean && s.value != 0.0F && s.value != 1.0F))
            return SensorResult::InvalidValue;
        if (s.tick > now) return SensorResult::InvalidTime;
        if (now - s.tick >= c.max_age) return SensorResult::Expired;
        if (slot.sample && (s.sequence <= slot.sample->sequence || s.tick < slot.sample->tick))
            return SensorResult::Replay;
        slot.sample = s;
        slot.rejected = false;
        return SensorResult::Ok;
    }
    return SensorResult::UnknownSource;
}
SensorResult SensorRegistry::evaluate(std::uint64_t now) noexcept
{
    if (!sealed_ || !size_) return SensorResult::Missing;
    if (!advance(now)) return SensorResult::InvalidTime;
    for (std::size_t i=0;i<size_;++i) {
        const auto& slot = slots_[i];
        if (slot.rejected) return SensorResult::InvalidValue;
        if (!slot.sample) return SensorResult::Missing;
        const auto& s = *slot.sample;
        if (s.tick > now) return SensorResult::InvalidTime;
        if (now - s.tick >= slot.config.max_age) return SensorResult::Expired;
        if (slot.config.unit == SensorUnit::Boolean ? s.value != 1.0F :
            s.value < slot.config.minimum_clearance_m) return SensorResult::Blocked;
    }
    return SensorResult::Ok;
}
} // namespace app::simulation
