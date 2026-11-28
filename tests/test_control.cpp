#include "motor_control/transforms.hpp"
#include "motor_control/pi_controller.hpp"
#include "motor_control/velocity_controller.hpp"
#include "application/drive_state.hpp"
#include "application/fault_manager.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

static void check(bool ok, const char *message) {
    if (!ok) { std::cerr << "FAIL: " << message << '\n'; std::exit(EXIT_FAILURE); }
}
static bool near(float a, float b, float tol=1e-4f) { return std::fabs(a-b) < tol; }
int main() {
    const auto ab = mc::clarke(1.0f, -0.5f, -0.5f);
    check(near(ab.alpha, 1.0f), "Clarke alpha");
    check(near(ab.beta, 0.0f), "Clarke beta");
    const auto dq = mc::park(ab, 0.0f);
    check(near(dq.d, 1.0f) && near(dq.q, 0.0f), "Park zero angle");
    const auto recovered = mc::inverse_park(mc::park({0.3f, -0.4f}, 0.8f), 0.8f);
    check(near(recovered.alpha, 0.3f) && near(recovered.beta, -0.4f), "Park roundtrip");
    mc::PIController pi(1.0f, 0.1f, -2.0f, 2.0f);
    check(near(pi.update(100.0f, 0.0f, 0.001f), 2.0f), "PI upper bound");
    check(near(pi.update(-100.0f, 0.0f, 0.001f), -2.0f), "PI lower bound");
    check(near(pi.update(1.0f, 0.0f, 0.0f), 0.0f), "PI invalid dt fail-closed");
    check(near(pi.update(std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.001f), 0.0f), "PI NaN fail-closed");
    mc::VelocityController speed_pi(0.5f, 0.01f, 2.0f);
    check(std::fabs(speed_pi.commanded_iq_a(1000.0f, 0.0f, 0.001f)) <= 2.0f, "velocity current bound");
    app::DriveStateMachine state;
    check(state.state() == app::DriveState::Disabled, "default disabled");
    check(!state.request_active(true, true, true, false), "activation requires ready state");
    check(!state.request_ready(false, true), "reject invalid readiness");
    check(state.request_ready(true, true), "ready when sensors and hardware OK");
    check(!state.request_active(false, true, true, false), "reject unauthorized activation");
    check(!state.request_active(true, false, true, false), "recheck hardware on activation");
    check(!state.request_active(true, true, false, false), "recheck sensors on activation");
    check(!state.request_active(true, true, true, true), "active fault blocks activation");
    check(state.state() == app::DriveState::FaultLatched, "activation fault latches");
    check(!state.clear_fault(true, true), "reset rejects an active fault");
    check(state.clear_fault(true, false), "explicit reset clears inactive fault");
    check(!state.request_active(true, true, true, false), "reset requires renewed readiness");
    check(state.request_ready(true, true), "can become ready after reset");
    check(!state.request_active(false, true, true, false), "reset requires fresh authorization");
    check(state.request_active(true, true, true, false), "authorized simulated activation");
    check(state.state() == app::DriveState::Active, "software model enters active");
    state.disable();
    check(state.state() == app::DriveState::Disabled, "disable exits active");
    check(state.request_ready(true, true) && state.request_active(true, true, true, false),
          "explicit steps can reactivate after disable");
    state.trip();
    state.disable();
    check(state.state() == app::DriveState::FaultLatched, "disable preserves latched fault");
    check(!state.request_ready(true, true), "fault latches readiness");
    check(!state.clear_fault(false), "fault cannot clear while hardware bad");
    check(state.clear_fault(true) && state.state() == app::DriveState::Disabled, "safe fault reset disabled");
    app::FaultManager faults;
    faults.report(app::Fault::SensorInvalid);
    check(faults.has_fault(), "fault reported");
    check(!faults.clear_all(true, false), "operator acknowledgement required");
    check(faults.clear_all(true, true) && !faults.has_fault(), "fault cleared");
    std::cout << "PASS: host control and state tests\n";
    // TODO: Add property/randomized, boundary, fault concurrency, numerical and timing tests.
}
