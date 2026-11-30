#include "system_configuration.hpp"
#include <cmath>

namespace app::simulation {
ConfigResult validate_configuration(const SystemConfiguration& c) noexcept
{
    if(!c.motor_count || c.motor_count>c.motors.size() ||
       !c.sensor_count || c.sensor_count>c.sensors.size()) return ConfigResult::InvalidCount;
    if(c.policy!=StopPolicy::Group && c.policy!=StopPolicy::Independent)
        return ConfigResult::InvalidPolicy;
    for(std::size_t i=0;i<c.motor_count;++i) {
        const auto& m=c.motors[i];
        if(!m.address.motor || !m.address.controller || !m.address.channel ||
           !m.source || !m.epoch || !m.max_age) return ConfigResult::InvalidMotor;
        for(std::size_t j=0;j<i;++j) {
            const auto& other=c.motors[j].address;
            if(m.address.motor==other.motor) return ConfigResult::DuplicateMotor;
            if(m.address.controller==other.controller && m.address.channel==other.channel)
                return ConfigResult::DuplicateResource;
        }
    }
    for(std::size_t i=0;i<c.sensor_count;++i) {
        const auto& s=c.sensors[i];
        if(!s.source || !s.frame || !s.max_age || !std::isfinite(s.minimum_clearance_m))
            return ConfigResult::InvalidSensor;
        if(s.kind==SensorKind::Camera || s.kind==SensorKind::Lidar) {
            if(s.unit!=SensorUnit::Metres || s.minimum_clearance_m<=0)
                return ConfigResult::InvalidSensor;
        } else if(s.kind==SensorKind::Legacy) {
            if(s.unit!=SensorUnit::Boolean || s.minimum_clearance_m!=0)
                return ConfigResult::InvalidSensor;
        } else return ConfigResult::InvalidSensor;
        for(std::size_t j=0;j<i;++j)
            if(s.source==c.sensors[j].source) return ConfigResult::DuplicateSensor;
    }
    return ConfigResult::Ok;
}
ConfiguredSystem::ConfiguredSystem(const SystemConfiguration& c) noexcept : system_(c.policy)
{
    result_=validate_configuration(c);
    if(result_!=ConfigResult::Ok) return;
    result_=ConfigResult::SetupFailed;
    for(std::size_t i=0;i<c.motor_count;++i)
        if(system_.add_motor(c.motors[i])!=SchedulerResult::Ok) {system_.stop_all(0);return;}
    for(std::size_t i=0;i<c.sensor_count;++i)
        if(system_.add_sensor(c.sensors[i])!=SensorResult::Ok) {system_.stop_all(0);return;}
    if(system_.initialize()!=SchedulerResult::Ok) {system_.stop_all(0);return;}
    result_=ConfigResult::Ok;
}
SensorResult ConfiguredSystem::ingest(const SensorObservation& s,std::uint64_t now) noexcept
{
    return result_==ConfigResult::Ok?system_.ingest(s,now):SensorResult::Missing;
}
SchedulerCycle ConfiguredSystem::submit(const CommandEnvelope& c,std::uint64_t now) noexcept
{
    if(result_!=ConfigResult::Ok) return {};
    return system_.submit(c,now);
}
SchedulerResult ConfiguredSystem::poll(std::uint64_t now) noexcept
{
    return result_==ConfigResult::Ok?system_.poll(now):SchedulerResult::NotReady;
}
StopReport ConfiguredSystem::stop(std::uint64_t now) noexcept
{
    return system_.stop_all(now);
}
}
