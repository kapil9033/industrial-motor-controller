#include "multi_motor_manager.hpp"
#include <cstdlib>
#include <iostream>

using namespace app;
using namespace app::simulation;
namespace {
void check(bool value, const char* message) {
    if (!value) { std::cerr << "FAIL: " << message << '\n'; std::exit(EXIT_FAILURE); }
}
const DriveCommandSnapshot active{DriveState::Active,false,
    {{true,false},{false,false},{false,true}},0.4F};
const MotorAddress addresses[]{{1,1,1},{2,1,2},{3,2,1},{4,2,2}};
void populate(MultiMotorManager& m) {
    for (auto a : addresses) check(m.add(a)==RegistryResult::Ok,"register");
}
void test_registry() {
    MultiMotorManager m(StopPolicy::Independent);
    check(m.route(addresses[0],active,true,0,0,10).routing==RegistryResult::NotReady,"uninitialized");
    check(m.add({0,1,1})==RegistryResult::InvalidAddress,"zero motor");
    check(m.add({1,0,1})==RegistryResult::InvalidAddress,"zero controller");
    populate(m);
    check(m.add({1,3,1})==RegistryResult::DuplicateMotor,"duplicate ID");
    check(m.add({5,1,1})==RegistryResult::DuplicateResource,"resource collision");
    for (std::uint8_t i=5;i<=8;++i) check(m.add({i,3,i})==RegistryResult::Ok,"capacity");
    check(m.add({9,3,9})==RegistryResult::Full,"full");
    check(m.initialize_all()==RegistryResult::Ok,"init");
    check(m.add({10,3,10})==RegistryResult::Sealed,"sealed");
    check(m.initialize_all()==RegistryResult::Sealed,"no reinit");
    check(m.route({1,2,1},active,true,0,0,10).routing==RegistryResult::InvalidAddress,"misroute");
    check(m.route({99,1,1},active,true,0,0,10).routing==RegistryResult::NotFound,"unknown");
    check(!m.observation(99),"unknown observation");
}
void test_policy(StopPolicy policy) {
    MultiMotorManager m(policy); populate(m);
    check(m.initialize_all()==RegistryResult::Ok,"four init");
    for (auto a:addresses) {
        auto r=m.route(a,active,true,0,0,10);
        check(r.cycle && r.cycle->simulated_execution_confirmed,"four execute");
        check(r.cycle->decision.request.motor_instance==a.motor,"correct motor");
    }
    MockResponses responses{}; responses.apply=MOTOR_BACKEND_RESULT_HARDWARE_FAULT;
    responses.disable=MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
    check(m.set_responses(1,responses)==RegistryResult::Ok,"inject");
    auto r=m.route(addresses[0],active,true,1,1,10);
    check(r.cycle && !r.cycle->simulated_execution_confirmed &&
          r.cycle->apply==MOTOR_BACKEND_RESULT_HARDWARE_FAULT,"fault");
    if (policy==StopPolicy::Group) {
        check(r.group_stopped && m.stopped(),"group latch");
        check(m.last_stop().attempted==4 &&
              m.last_stop().results[0]==MOTOR_BACKEND_RESULT_EXECUTION_FAILURE &&
              m.last_stop().results[3]==MOTOR_BACKEND_RESULT_OK,"all stop outcomes");
        check(m.route(addresses[1],active,true,2,2,10).routing==RegistryResult::Stopped,"group blocked");
    } else {
        check(!m.stopped() && !r.group_stopped,"independent");
        auto next=m.route(addresses[1],active,true,2,2,10);
        check(next.cycle && next.cycle->simulated_execution_confirmed,"other motor");
        auto failed=m.route(addresses[0],active,true,2,2,10);
        check(failed.cycle && !failed.cycle->apply,"fault sticky");
        check(m.stop_all().attempted==4,"explicit stop all");
        check(m.stopped(),"stopped");
    }
}
void test_init_failure() {
    MultiMotorManager m(StopPolicy::Independent); populate(m);
    MockResponses responses{}; responses.init=MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
    check(m.set_responses(2,responses)==RegistryResult::Ok,"inject init");
    check(m.initialize_all()==RegistryResult::InitFailed && m.stopped(),"failed init group stop");
    check(m.last_stop().attempted==4,"stop partial init");
}
}
int main() {
    test_registry();
    test_policy(StopPolicy::Independent);
    test_policy(StopPolicy::Group);
    test_init_failure();
    std::cout << "PASS: multi-motor registry simulation\n";
}
