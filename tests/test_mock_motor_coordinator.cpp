#include "mock_motor_coordinator.hpp"
#include <cstdlib>
#include <iostream>
#include <type_traits>

using namespace app;
using namespace app::simulation;
namespace {
void check(bool value, const char* message)
{
    if (!value) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
const DriveCommandSnapshot active{DriveState::Active,false,
    {{true,false},{false,false},{false,true}},0.4F};

void test_normal()
{
    MockMotorCoordinator a(1,1), b(2,1);
    check(a.initialize() == MOTOR_BACKEND_RESULT_OK && b.initialize() == MOTOR_BACKEND_RESULT_OK,"init");
    auto r = a.cycle(active,true);
    check(r.simulated_execution_confirmed && r.apply == MOTOR_BACKEND_RESULT_OK &&
          r.pre_status == MOTOR_BACKEND_RESULT_OK && r.post_status == MOTOR_BACKEND_RESULT_OK &&
          !r.disable,"execute");
    check(a.last_request().motor_instance == 1 && a.last_request().duty_cycle == 400,"request");
    check(a.observation().status_valid && a.observation().operations == nullptr &&
          a.observation().backend_data == nullptr,"diagnostics only");
    check(b.apply_count() == 0,"independent");
    auto zero = active; zero.duty = 0.0F;
    r = b.cycle(zero,true);
    check(r.simulated_execution_confirmed && b.last_request().motor_instance == 2 &&
          b.last_request().duty_cycle == 0,"zero is execute");
    r = a.cycle(active,false);
    check(r.decision.reason == RequestReason::Unauthorized && !r.apply &&
          r.disable == MOTOR_BACKEND_RESULT_OK && !r.simulated_execution_confirmed,"authorization loss");
    check(!a.observation().status_valid && !a.last_request().is_valid,"disable not status");
    auto fault = active; fault.fault = true;
    r = b.cycle(fault,true);
    check(r.decision.reason == RequestReason::Fault && !r.apply &&
          r.disable == MOTOR_BACKEND_RESULT_OK,"drive fault");
}

void test_failures()
{
    for (unsigned i=0;i<3;++i) {
        MockMotorCoordinator a(1,1);
        check(a.initialize() == MOTOR_BACKEND_RESULT_OK,"init failure fixture");
        MockResponses responses{};
        if (i==0) responses.apply = MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
        if (i==1) responses.status = MOTOR_BACKEND_RESULT_HARDWARE_FAULT;
        if (i==2) {
            responses.apply = MOTOR_BACKEND_RESULT_HARDWARE_FAULT;
            responses.disable = MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
        }
        a.set_responses(responses);
        auto r = a.cycle(active,true);
        check(!r.simulated_execution_confirmed && r.disable.has_value(),"fallback disable");
        if (i==0) check(r.apply == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE &&
                        r.disable == MOTOR_BACKEND_RESULT_OK,"preserve failure");
        if (i==1) check(!r.apply && r.pre_status == MOTOR_BACKEND_RESULT_HARDWARE_FAULT,"pre fault");
        if (i==2) check(r.apply == MOTOR_BACKEND_RESULT_HARDWARE_FAULT &&
                        r.disable == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE,"dual failure");
        check(a.observation().dispatch_inhibited && !a.observation().status_valid,"sticky inhibit");
        if (i!=0) check(a.observation().fault_latched,"sticky fault");
        const auto count = a.apply_count();
        a.set_responses({});
        r = a.cycle(active,true);
        check(!r.apply && !r.simulated_execution_confirmed && a.apply_count()==count,"no retry");
        check(a.observation().dispatch_inhibited,"no recovery");
    }
    MockMotorCoordinator failed(3,2);
    MockResponses responses{}; responses.init = MOTOR_BACKEND_RESULT_UNSUPPORTED;
    failed.set_responses(responses);
    check(failed.initialize() == MOTOR_BACKEND_RESULT_UNSUPPORTED,"failed init");
    auto r = failed.cycle(active,true);
    check(!r.apply && r.disable == MOTOR_BACKEND_RESULT_OK,"partial init disable");
    failed.set_responses({});
    check(failed.initialize() == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE,"no reinit");
    MockMotorCoordinator invalid(0,1);
    check(invalid.initialize() == MOTOR_BACKEND_RESULT_INVALID_REQUEST,"invalid identity");
    r = invalid.cycle(active,true);
    check(r.decision.reason == RequestReason::InvalidMotor && !r.apply &&
          r.disable == MOTOR_BACKEND_RESULT_INVALID_REQUEST,"unbound");
}
void test_supervision()
{
    for (unsigned i=0;i<2;++i) {
        MockMotorCoordinator a(1,1);
        check(a.initialize() == MOTOR_BACKEND_RESULT_OK,"post fixture");
        MockResponses responses{};
        if (i==0) responses.post_status = MOTOR_BACKEND_RESULT_HARDWARE_FAULT;
        else responses.post_state_mismatch = true;
        a.set_responses(responses);
        auto r = a.cycle(active,true);
        check(r.apply == MOTOR_BACKEND_RESULT_OK && r.disable == MOTOR_BACKEND_RESULT_OK &&
              !r.simulated_execution_confirmed && r.inhibit == SimulationInhibit::BackendFailure,
              "post apply failure/mismatch disables");
        check(r.post_status == (i==0 ? MOTOR_BACKEND_RESULT_HARDWARE_FAULT :
                                      MOTOR_BACKEND_RESULT_OK),"post outcome preserved");
        a.set_responses({});
        r = a.cycle(active,true);
        check(!r.apply && a.apply_count()==1,"sticky coordinator inhibit");
    }
    MockMotorCoordinator a(1,1), b(2,1);
    check(a.initialize()==MOTOR_BACKEND_RESULT_OK && b.initialize()==MOTOR_BACKEND_RESULT_OK,"timed init");
    check(a.timed_cycle(active,true,10,14,5).simulated_execution_confirmed,"fresh command");
    auto r=a.timed_cycle(active,true,10,15,5);
    check(!r.apply && r.disable==MOTOR_BACKEND_RESULT_OK &&
          r.inhibit==SimulationInhibit::CommandExpired,"expiry boundary");
    check(!a.timed_cycle(active,true,16,16,5).apply,"fresh cannot clear expiry");
    check(b.timed_cycle(active,true,16,16,5).simulated_execution_confirmed,"independent");
    r=b.timed_cycle(active,true,15,15,5);
    check(!r.apply && r.inhibit==SimulationInhibit::ClockInvalid,"clock regression");
    MockMotorCoordinator future(3,1), zero(4,1), trip(5,1), fault(6,1);
    check(future.initialize()==MOTOR_BACKEND_RESULT_OK && zero.initialize()==MOTOR_BACKEND_RESULT_OK &&
          trip.initialize()==MOTOR_BACKEND_RESULT_OK && fault.initialize()==MOTOR_BACKEND_RESULT_OK,"init");
    check(future.timed_cycle(active,true,11,10,5).inhibit==SimulationInhibit::ClockInvalid,"future timestamp");
    check(zero.timed_cycle(active,true,10,10,0).inhibit==SimulationInhibit::ClockInvalid,"zero age");
    check(trip.cycle(active,true).simulated_execution_confirmed,"before event");
    check(trip.trip(SimulationInhibit::ExternalTrip)==MOTOR_BACKEND_RESULT_OK,"event disable");
    check(!trip.cycle(active,true).apply,"event sticky");
    auto f=active; f.fault=true;
    check(fault.cycle(f,true).inhibit==SimulationInhibit::DriveFault,"drive fault latch");
    check(!fault.cycle(active,true).apply,"drive fault cannot auto recover");
}
}
int main()
{
    static_assert(!std::is_copy_constructible_v<MockMotorCoordinator>);
    static_assert(!std::is_move_constructible_v<MockMotorCoordinator>);
    test_normal();
    test_failures();
    test_supervision();
    std::cout << "PASS: mock coordinator\n";
}
