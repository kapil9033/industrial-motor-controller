#include "application/bench_control.hpp"
#include <algorithm>

namespace app::bench {
Controller::Controller(Config config) noexcept : config_(config)
{
    if (!config.max_duty_permille || config.max_duty_permille>1000 ||
        !config.current_limit_ma || !config.ramp_per_update ||
        config.ramp_per_update>config.max_duty_permille ||
        !config.max_sample_age_ticks) trip(Fault::InvalidConfig);
}
void Controller::trip(Fault fault) noexcept
{
    if (status_.fault==Fault::None) status_.fault=fault;
    stop();
}
void Controller::stop() noexcept
{
    status_.requested_permille=0;
    status_.planned_permille=0;
}
Status Controller::update(std::uint16_t demand, Feedback f,
                          std::uint64_t now) noexcept
{
    if (f.hardware_trip) trip(Fault::HardwareTrip);
    if (f.thermal_trip) trip(Fault::ThermalTrip);
    if (seen_tick_ && now<last_tick_) trip(Fault::ClockRegression);
    const bool new_tick=!seen_tick_ || now>last_tick_;
    seen_tick_=true;
    last_tick_=now;
    if (!f.valid) trip(Fault::InvalidFeedback);
    else if (f.sample_tick>now || now-f.sample_tick>=config_.max_sample_age_ticks)
        trip(Fault::StaleFeedback);
    else if (f.absolute_current_ma>=config_.current_limit_ma)
        trip(Fault::Overcurrent);
    if (!BENCH_TEST_MODE || status_.fault!=Fault::None || demand==0) {
        stop();
        return status_;
    }
    status_.requested_permille=std::min(demand,config_.max_duty_permille);
    if (status_.planned_permille>status_.requested_permille)
        status_.planned_permille=status_.requested_permille;
    else if (new_tick)
        status_.planned_permille=static_cast<std::uint16_t>(
            std::min<unsigned>(status_.requested_permille,
                static_cast<unsigned>(status_.planned_permille)+config_.ramp_per_update));
    return status_;
}
} // namespace app::bench
