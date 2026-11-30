#include "mock_motor_coordinator.hpp"

namespace app::simulation {

const motor_backend_operations_t MockMotorCoordinator::operations_{
    init_cb, apply_cb, disable_cb, status_cb
};

MockMotorCoordinator::MockMotorCoordinator(std::uint8_t motor_id,
                                           std::uint8_t controller_id) noexcept
{
    // Invalid identity leaves the generic context unbound.
    (void)motor_backend_context_init(&context_, motor_id, controller_id, this, &operations_);
}

MockMotorCoordinator& MockMotorCoordinator::self(motor_backend_context_t* c) noexcept
{
    return *static_cast<MockMotorCoordinator*>(c->backend_data);
}

motor_backend_result_t MockMotorCoordinator::init_cb(motor_backend_context_t* c) noexcept
{
    auto& m = self(c);
    if (m.responses_.init == MOTOR_BACKEND_RESULT_OK)
        m.mock_state_ = MOTOR_BACKEND_STATE_DISABLED;
    return m.responses_.init;
}

motor_backend_result_t MockMotorCoordinator::apply_cb(motor_backend_context_t* c,
                                                      const motor_execution_request_t* r) noexcept
{
    auto& m = self(c);
    ++m.applies_;
    if (m.responses_.apply == MOTOR_BACKEND_RESULT_OK) {
        m.last_request_ = *r;
        m.mock_state_ = MOTOR_BACKEND_STATE_ACTIVE;
    }
    return m.responses_.apply;
}

motor_backend_result_t MockMotorCoordinator::disable_cb(motor_backend_context_t* c) noexcept
{
    auto& m = self(c);
    ++m.disables_;
    if (m.responses_.disable == MOTOR_BACKEND_RESULT_OK) {
        m.mock_state_ = MOTOR_BACKEND_STATE_DISABLED;
        m.last_request_ = motor_execution_request_init();
    }
    return m.responses_.disable;
}

motor_backend_result_t MockMotorCoordinator::status_cb(motor_backend_context_t* c,
                                                       motor_backend_state_t* s,
                                                       motor_backend_error_t* e) noexcept
{
    const auto& m = self(c);
    const auto result = m.post_query_ && m.responses_.post_status.has_value()
        ? *m.responses_.post_status : m.responses_.status;
    if (result == MOTOR_BACKEND_RESULT_OK) {
        *s = m.post_query_ && m.responses_.post_state_mismatch
            ? MOTOR_BACKEND_STATE_DISABLED : m.mock_state_;
        *e = MOTOR_BACKEND_ERROR_OK;
    }
    return result;
}

motor_backend_result_t MockMotorCoordinator::initialize() noexcept
{
    if (inhibit_ != SimulationInhibit::None)
        return context_.fault_latched ? MOTOR_BACKEND_RESULT_HARDWARE_FAULT
                                      : MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
    const auto result = motor_backend_init(&context_);
    if (context_.dispatch_inhibited) latch(SimulationInhibit::BackendFailure);
    return result;
}

motor_backend_context_t MockMotorCoordinator::observation() const noexcept
{
    auto copy = context_;
    // Return diagnostic values only, not a second callable context.
    copy.operations = nullptr;
    copy.backend_data = nullptr;
    return copy;
}

CycleResult MockMotorCoordinator::cycle(const DriveCommandSnapshot& snapshot,
                                        bool authorized) noexcept
{
    CycleResult result{};
    result.decision = make_execution_request(snapshot, context_.motor_id, authorized);
    if (snapshot.fault || snapshot.state == DriveState::FaultLatched)
        latch(SimulationInhibit::DriveFault);
    if (result.decision.intent == RequestIntent::Execute && inhibit_ == SimulationInhibit::None) {
        // Refresh simulated observation; never dispatch on unknown/fault/inhibit.
        result.pre_status = motor_backend_get_status(&context_);
        if (*result.pre_status == MOTOR_BACKEND_RESULT_OK && context_.status_valid &&
            !context_.dispatch_inhibited && !context_.fault_latched) {
            result.apply = motor_backend_apply_request(&context_, &result.decision.request);
            if (*result.apply == MOTOR_BACKEND_RESULT_OK) {
                post_query_ = true;
                result.post_status = motor_backend_get_status(&context_);
                post_query_ = false;
                if (*result.post_status == MOTOR_BACKEND_RESULT_OK &&
                    context_.status_valid && context_.confirmed_state == MOTOR_BACKEND_STATE_ACTIVE) {
                    result.simulated_execution_confirmed = true;
                    return result;
                }
            }
        }
        latch(SimulationInhibit::BackendFailure);
    }
    // Preserve original operation outcomes even when fallback disable succeeds.
    result.disable = motor_backend_disable(&context_);
    if (*result.disable != MOTOR_BACKEND_RESULT_OK)
        latch(SimulationInhibit::BackendFailure);
    result.inhibit = inhibit_;
    // No implicit retry, reinitialization, or clearing either latch.
    return result;
}

void MockMotorCoordinator::latch(SimulationInhibit reason) noexcept
{
    if (inhibit_ == SimulationInhibit::None && reason != SimulationInhibit::None)
        inhibit_ = reason;
}

motor_backend_result_t MockMotorCoordinator::trip(SimulationInhibit reason) noexcept
{
    // Serialized synthetic event delivery, not asynchronous hardware protection.
    latch(reason == SimulationInhibit::None ? SimulationInhibit::ExternalTrip : reason);
    return motor_backend_disable(&context_);
}

CycleResult MockMotorCoordinator::timed_cycle(const DriveCommandSnapshot& snapshot,
                                              bool authorized, std::uint64_t issued_tick,
                                              std::uint64_t now_tick, std::uint64_t max_age) noexcept
{
    if ((last_tick_ && now_tick < *last_tick_) || issued_tick > now_tick || max_age == 0U)
        latch(SimulationInhibit::ClockInvalid);
    else if (now_tick - issued_tick >= max_age)
        latch(SimulationInhibit::CommandExpired);
    last_tick_ = now_tick;
    return cycle(snapshot, authorized);
}

} // namespace app::simulation
