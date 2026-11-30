#include "hardware_profile_plan.hpp"
#include <cmath>
namespace app::planning {
BoardProfile nucleo_inventory() noexcept
{
    // One planned logical axis, not a claim of available physical resources.
    return {"NUCLEO-G474RE","MB1367-G474RE-D01",Provenance::Reported,1,true,false};
}
InverterProfile ihm08_inventory() noexcept
{
    return {"X-NUCLEO-IHM08M1","MB1191-C01 Rev C",Provenance::Reported,8.0F,48.0F,15.0F};
}
namespace {
bool positive(const std::optional<float>& v) noexcept
{ return !v || (std::isfinite(*v) && *v>0); }
bool known(Provenance p) noexcept
{ return p==Provenance::Synthetic || p==Provenance::Reported || p==Provenance::Unknown; }
bool same_board(const BoardProfile& a,const BoardProfile& b) noexcept
{
    return a.model==b.model && a.revision==b.revision && a.provenance==b.provenance &&
        a.logical_channels==b.logical_channels && a.hall_interface==b.hall_interface &&
        a.encoder_interface==b.encoder_interface;
}
}
Compatibility screen(const MotorProfile& m,const BoardProfile& b,const InverterProfile& inv) noexcept
{
    using namespace mc::profiles;
    const auto state=validate_motor(m);
    if(state==MotorProfileResult::Invalid || !known(b.provenance) || !known(inv.provenance) ||
       b.model.empty() || b.revision.empty() || !b.logical_channels ||
       inv.model.empty() || inv.revision.empty() ||
       !positive(inv.bus_min_v) || !positive(inv.bus_max_v) || !positive(inv.rated_current_a) ||
       (inv.bus_min_v && inv.bus_max_v && *inv.bus_min_v>*inv.bus_max_v))
        return Compatibility::Invalid;
    if((m.feedback==Feedback::Hall && !b.hall_interface) ||
       (m.feedback==Feedback::Encoder && !b.encoder_interface))
        return Compatibility::Incompatible;
    if((m.nominal_voltage_v && inv.bus_min_v && *m.nominal_voltage_v<*inv.bus_min_v) ||
       (m.nominal_voltage_v && inv.bus_max_v && *m.nominal_voltage_v>*inv.bus_max_v) ||
       (m.rated_current_a && inv.rated_current_a && *m.rated_current_a>*inv.rated_current_a))
        return Compatibility::Incompatible;
    if(state==MotorProfileResult::Incomplete || !inv.bus_min_v || !inv.bus_max_v ||
       !inv.rated_current_a || m.provenance==Provenance::Unknown ||
       b.provenance==Provenance::Unknown || inv.provenance==Provenance::Unknown)
        return Compatibility::Incomplete;
    return Compatibility::NominalMatchOnly;
}
PlanResult validate_plan(const Plan& p) noexcept
{
    if(!p.count || p.count>p.axes.size()) return PlanResult::InvalidCount;
    bool incomplete=false,incompatible=false;
    for(std::size_t i=0;i<p.count;++i) {
        const auto& a=p.axes[i];
        if(!a.motor || !a.controller || !a.channel || a.channel>a.board.logical_channels ||
           a.motor>255 || a.controller>255 || a.channel>255) return PlanResult::InvalidIdentity;
        for(std::size_t j=0;j<i;++j) {
            const auto& b=p.axes[j];
            if(a.motor==b.motor) return PlanResult::DuplicateMotor;
            if(a.controller==b.controller) {
                if(a.channel==b.channel) return PlanResult::DuplicateChannel;
                if(!same_board(a.board,b.board)) return PlanResult::ConflictingBoard;
            }
        }
        const auto r=screen(a.motor_profile,a.board,a.inverter);
        if(r==Compatibility::Invalid) return PlanResult::InvalidProfile;
        if(r==Compatibility::Incomplete) incomplete=true;
        if(r==Compatibility::Incompatible) incompatible=true;
    }
    if(incompatible) return PlanResult::Incompatible;
    if(incomplete) return PlanResult::Incomplete;
    return PlanResult::NominalMatchOnly;
}
}
