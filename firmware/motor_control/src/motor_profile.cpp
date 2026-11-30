#include "motor_control/profiles/motor_profile.hpp"
#include "motor_control/profiles/db42s03_hall_profile.hpp"
#include <cmath>

namespace mc::profiles {
MotorProfileResult validate_motor(const MotorProfile& p) noexcept
{
    if(p.model.empty() || (p.feedback!=Feedback::Hall && p.feedback!=Feedback::Encoder) ||
       (p.provenance!=Provenance::Synthetic && p.provenance!=Provenance::Reported &&
        p.provenance!=Provenance::Unknown)) return MotorProfileResult::Invalid;
    for(const auto& v:{p.nominal_voltage_v,p.rated_current_a,p.rated_speed_rpm})
        if(v && (!std::isfinite(*v) || *v<=0)) return MotorProfileResult::Invalid;
    if(p.pole_pairs && !*p.pole_pairs) return MotorProfileResult::Invalid;
    if(p.feedback==Feedback::Hall) {
        if(p.encoder_counts_per_rev || (p.hall_sequence && !HallDecoder::is_valid_sequence(*p.hall_sequence)))
            return MotorProfileResult::Invalid;
    } else if(p.hall_sequence || (p.encoder_counts_per_rev && !*p.encoder_counts_per_rev))
        return MotorProfileResult::Invalid;
    if(!p.nominal_voltage_v || !p.rated_current_a || !p.rated_speed_rpm || !p.pole_pairs ||
       (p.feedback==Feedback::Hall && !p.hall_sequence) ||
       (p.feedback==Feedback::Encoder && !p.encoder_counts_per_rev))
        return MotorProfileResult::Incomplete;
    return MotorProfileResult::Complete;
}
MotorProfile db42s03_inventory() noexcept
{
    using P=DB42S03HallProfile;
    return {"DB42S03",Feedback::Hall,Provenance::Reported,
            P::rated_voltage_v,P::rated_current_a,P::rated_speed_rpm,
            P::observed_sequence,std::nullopt,P::pole_pairs};
}
MotorProfile encoder_inventory() noexcept
{
    MotorProfile p{};p.model="DB42-K2V41445";p.feedback=Feedback::Encoder;
    p.provenance=Provenance::Reported;return p;
}
}
