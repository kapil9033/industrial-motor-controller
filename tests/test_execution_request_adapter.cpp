#include "application/execution_request_adapter.hpp"
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
void check(bool value, const char* message)
{
    if (!value) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

using app::RequestIntent;
using app::RequestReason;

void rejected(const app::DriveCommandSnapshot& s, std::uint8_t id, bool auth,
              RequestReason reason)
{
    const auto result = app::make_execution_request(s, id, auth);
    check(result.intent == RequestIntent::Disable && result.reason == reason,
          "explicit disable reason");
    check(!motor_execution_request_validate(&result.request) &&
          result.request.motor_instance == 0U &&
          result.request.phase_u_role == MOTOR_PHASE_FLOAT &&
          result.request.phase_v_role == MOTOR_PHASE_FLOAT &&
          result.request.phase_w_role == MOTOR_PHASE_FLOAT &&
          result.request.duty_cycle == 0, "canonical invalid request");
}

void test_patterns()
{
    constexpr std::array<mc::PhaseInputs, 3> phases{{{true,true},{false,false},{false,true}}};
    constexpr std::array<motor_phase_role_t, 3> roles{{MOTOR_PHASE_SOURCE,MOTOR_PHASE_SINK,MOTOR_PHASE_FLOAT}};
    unsigned accepted = 0;
    for (std::size_t u = 0; u < 3; ++u)
        for (std::size_t v = 0; v < 3; ++v)
            for (std::size_t w = 0; w < 3; ++w) {
                app::DriveCommandSnapshot s{app::DriveState::Active,false,
                    {phases[u],phases[v],phases[w]},0.4F};
                if (u == v || v == w || u == w) {
                    rejected(s, 1, true, u == 2 && v == 2 && w == 2 ?
                             RequestReason::AllOff : RequestReason::InvalidPattern);
                } else {
                    const auto r = app::make_execution_request(s, 1, true);
                    check(r.intent == RequestIntent::Execute &&
                          r.reason == RequestReason::Accepted &&
                          motor_execution_request_validate(&r.request), "valid permutation");
                    check(r.request.phase_u_role == roles[u] &&
                          r.request.phase_v_role == roles[v] &&
                          r.request.phase_w_role == roles[w] &&
                          r.request.duty_cycle == 400 && r.request.motor_instance == 1,
                          "roles and duty retained");
                    ++accepted;
                }
            }
    check(accepted == 6, "six permutations");
}

void test_rejections_and_duty()
{
    const app::DriveCommandSnapshot good{app::DriveState::Active,false,
        {{true,true},{false,false},{false,true}},0.5F};
    rejected(good, 0, true, RequestReason::InvalidMotor);
    rejected(good, 1, false, RequestReason::Unauthorized);
    auto s = good;
    s.fault = true;
    rejected(s, 1, true, RequestReason::Fault);
    s = good; s.state = app::DriveState::FaultLatched;
    rejected(s, 1, true, RequestReason::Fault);
    s.state = app::DriveState::Disabled;
    rejected(s, 1, true, RequestReason::NotActive);
    s.state = app::DriveState::Ready;
    rejected(s, 1, true, RequestReason::NotActive);
    s.state = static_cast<app::DriveState>(99);
    rejected(s, 1, true, RequestReason::InvalidState);
    s = good; s.pattern.u = {true,false};
    rejected(s, 1, true, RequestReason::InvalidPattern);
    for (float duty : {-0.01F,1.01F,std::numeric_limits<float>::quiet_NaN(),
                       std::numeric_limits<float>::infinity(),
                       -std::numeric_limits<float>::infinity()}) {
        s = good; s.duty = duty;
        rejected(s, 1, true, RequestReason::InvalidDuty);
    }
    struct DutyCase { float duty; int expected; };
    for (const auto& item : std::array<DutyCase,5>{{{0.0F,0},{1.0F,1000},
             {0.1234F,123},{0.1236F,124},{0.0625F,63}}}) {
        s = good; s.duty = item.duty;
        const auto r = app::make_execution_request(s, 255, true);
        check(r.intent == RequestIntent::Execute && r.request.motor_instance == 255 &&
              r.request.duty_cycle == item.expected, "bounded rounding");
    }
}

void test_drive_snapshot()
{
    const mc::HallDecoder::Sequence sequence{{1,3,2,6,4,5}};
    app::SixStepDrive a(sequence), b(sequence);
    const mc::GatePattern p{{true,true},{false,false},{false,true}};
    mc::CommutationTable table{};
    // Synthetic fixture, deliberately not a physical motor alignment table.
    table.forward.fill(p);
    table.reverse.fill(p);
    check(a.configure_commutation(table) && a.set_pwm({20000U,0.25F}), "setup a");
    check(a.arm_motor_run({
        true,true,true,true,true,true,true,true,true,true
    }), "execution adapter fixture arms motor run");
    a.sample_hall(sequence[0]);
    check(a.start(true,true,true), "software start");
    const auto r = app::make_execution_request(app::snapshot_command(a), 1, true);
    check(r.intent == RequestIntent::Execute && r.request.duty_cycle == 250, "drive snapshot");
    rejected(app::snapshot_command(b), 2, true, RequestReason::NotActive);
    a.sample_hall(0);
    rejected(app::snapshot_command(a), 1, true, RequestReason::Fault);
    rejected(app::snapshot_command(b), 2, true, RequestReason::NotActive);
}
}

int main()
{
    test_patterns();
    test_rejections_and_duty();
    test_drive_snapshot();
    std::cout << "PASS: host execution request adapter\n";
}
