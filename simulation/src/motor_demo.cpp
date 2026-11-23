#include "motor_control/velocity_controller.hpp"
#include "application/drive_state.hpp"
#include <iostream>
int main() {
    app::DriveStateMachine drive;
    mc::VelocityController velocity_pi(0.05f, 0.6f, 2.0f);
    constexpr float dt_s = 0.001f;
    float speed_rad_s = 0.0f;
    constexpr float target_rad_s = 50.0f;
    std::cout << "SIMULATION ONLY - outputs remain hardware-disabled\n";
    std::cout << "time_s,speed_rad_s,iq_request_a\n";
    for (int tick = 0; tick < 1000; ++tick) {
        const float iq = velocity_pi.commanded_iq_a(target_rad_s, speed_rad_s, dt_s);
        // Synthetic response: illustrative only, not a PMSM/BLDC plant model.
        speed_rad_s += dt_s * (35.0f * iq - 0.75f * speed_rad_s);
        if (tick % 100 == 0) std::cout << (tick * dt_s) << ',' << speed_rad_s << ',' << iq << '\n';
    }
    (void)drive;
    // TODO: Replace toy response with parameterized physical model and fault injection.
}
