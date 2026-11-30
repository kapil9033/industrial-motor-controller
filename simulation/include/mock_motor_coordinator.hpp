#pragma once
#include "application/execution_request_adapter.hpp"
#include "motor_backend.h"
#include <optional>

namespace app::simulation {

// Test-only coordinator owns both the generic context and its mock storage.
// No external operations table or backend pointer can be injected.
// Caller serializes access; neither copy nor move is allowed.
struct MockResponses {
    motor_backend_result_t init{MOTOR_BACKEND_RESULT_OK};
    motor_backend_result_t apply{MOTOR_BACKEND_RESULT_OK};
    motor_backend_result_t disable{MOTOR_BACKEND_RESULT_OK};
    motor_backend_result_t status{MOTOR_BACKEND_RESULT_OK};
    std::optional<motor_backend_result_t> post_status{};
    bool post_state_mismatch{false};
};

enum class SimulationInhibit { None, DriveFault, CommandExpired, ClockInvalid, ExternalTrip, BackendFailure };

struct CycleResult {
    RequestDecision decision;
    std::optional<motor_backend_result_t> pre_status;
    std::optional<motor_backend_result_t> apply;
    std::optional<motor_backend_result_t> disable;
    std::optional<motor_backend_result_t> post_status;
    bool simulated_execution_confirmed{false};
    SimulationInhibit inhibit{SimulationInhibit::None};
};

class MockMotorCoordinator final {
public:
    MockMotorCoordinator(std::uint8_t motor_id, std::uint8_t controller_id) noexcept;
    MockMotorCoordinator(const MockMotorCoordinator&) = delete;
    MockMotorCoordinator& operator=(const MockMotorCoordinator&) = delete;
    MockMotorCoordinator(MockMotorCoordinator&&) = delete;
    MockMotorCoordinator& operator=(MockMotorCoordinator&&) = delete;

    void set_responses(MockResponses responses) noexcept { responses_ = responses; }
    motor_backend_result_t initialize() noexcept;
    CycleResult cycle(const DriveCommandSnapshot& snapshot, bool authorized) noexcept;
    // Explicit deterministic time inputs; no wall clock or ISR access.
    CycleResult timed_cycle(const DriveCommandSnapshot& snapshot, bool authorized,
                            std::uint64_t issued_tick, std::uint64_t now_tick,
                            std::uint64_t max_age) noexcept;
    motor_backend_result_t trip(SimulationInhibit reason) noexcept;
    SimulationInhibit inhibit() const noexcept { return inhibit_; }
    motor_backend_context_t observation() const noexcept;
    unsigned apply_count() const noexcept { return applies_; }
    unsigned disable_count() const noexcept { return disables_; }
    motor_execution_request_t last_request() const noexcept { return last_request_; }

private:
    void latch(SimulationInhibit reason) noexcept;
    static MockMotorCoordinator& self(motor_backend_context_t* c) noexcept;
    static motor_backend_result_t init_cb(motor_backend_context_t* c) noexcept;
    static motor_backend_result_t apply_cb(motor_backend_context_t* c,
                                          const motor_execution_request_t* r) noexcept;
    static motor_backend_result_t disable_cb(motor_backend_context_t* c) noexcept;
    static motor_backend_result_t status_cb(motor_backend_context_t* c,
                                           motor_backend_state_t* s,
                                           motor_backend_error_t* e) noexcept;
    static const motor_backend_operations_t operations_;
    motor_backend_context_t context_{};
    MockResponses responses_{};
    motor_backend_state_t mock_state_{MOTOR_BACKEND_STATE_UNKNOWN};
    motor_execution_request_t last_request_{motor_execution_request_init()};
    unsigned applies_{0}, disables_{0};
    SimulationInhibit inhibit_{SimulationInhibit::None};
    bool post_query_{false};
    std::optional<std::uint64_t> last_tick_{};
};

} // namespace app::simulation
