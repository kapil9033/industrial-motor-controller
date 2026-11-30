#include "motor_backend.h"
#include "stm32_motor_backend.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); exit(EXIT_FAILURE); } } while (0)

typedef struct {
    motor_backend_result_t result;
    motor_backend_state_t state;
    unsigned applies;
    unsigned disables;
    int16_t last_duty;
    unsigned inits;
    unsigned queries;
    motor_backend_error_t status_error;
} mock_t;

static motor_backend_result_t init(motor_backend_context_t *c)
{ mock_t *m = c->backend_data; ++m->inits; return m->result; }
static motor_backend_result_t apply(motor_backend_context_t *c, const motor_execution_request_t *r)
{
    mock_t *m = c->backend_data;
    ++m->applies;
    m->last_duty = r->duty_cycle;
    return m->result;
}
static motor_backend_result_t disable(motor_backend_context_t *c)
{
    mock_t *m = c->backend_data;
    ++m->disables;
    return m->result;
}
static motor_backend_result_t status(motor_backend_context_t *c, motor_backend_state_t *s,
                                     motor_backend_error_t *e)
{
    mock_t *m = c->backend_data;
    ++m->queries;
    *s = m->state; /* deliberately writes even on failure */
    *e = m->status_error;
    return m->result;
}
static const motor_backend_operations_t ops = {init, apply, disable, status};

static motor_execution_request_t request(uint8_t id, int16_t duty)
{
    return motor_execution_request_create(id, MOTOR_PHASE_SOURCE, MOTOR_PHASE_SINK,
                                          MOTOR_PHASE_FLOAT, duty);
}

static void test_request(void)
{
    motor_execution_request_t r = motor_execution_request_init();
    CHECK(!motor_execution_request_validate(&r));
    CHECK(!motor_execution_request_validate(NULL));
    r = request(1, 0); CHECK(motor_execution_request_validate(&r));
    r = request(255, 1000); CHECK(motor_execution_request_validate(&r));
    r = request(0, 1); CHECK(!r.is_valid);
    r = request(1, -1); CHECK(!r.is_valid);
    r = request(1, 1001); CHECK(!r.is_valid);
    r = motor_execution_request_create(1, MOTOR_PHASE_SOURCE, MOTOR_PHASE_SOURCE,
                                        MOTOR_PHASE_FLOAT, 10);
    CHECK(!r.is_valid);
    r = motor_execution_request_create(1, (motor_phase_role_t)99, MOTOR_PHASE_SINK,
                                        MOTOR_PHASE_FLOAT, 10);
    CHECK(!r.is_valid);
}

static void bind_mock(motor_backend_context_t *c, mock_t *m, uint8_t id)
{
    CHECK(motor_backend_context_init(c, id, 1, m, &ops) == MOTOR_BACKEND_RESULT_OK);
    CHECK(!c->status_valid && !c->dispatch_inhibited && !c->fault_latched);
    CHECK(c->confirmed_state == MOTOR_BACKEND_STATE_UNKNOWN);
}

static void test_generic(void)
{
    motor_backend_context_t a, b;
    mock_t ma = {.result = MOTOR_BACKEND_RESULT_OK, .state = MOTOR_BACKEND_STATE_DISABLED};
    mock_t mb = {.result = MOTOR_BACKEND_RESULT_OK, .state = MOTOR_BACKEND_STATE_DISABLED};
    bind_mock(&a, &ma, 1);
    bind_mock(&b, &mb, 2);
    motor_execution_request_t r = request(1, 0);
    CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT);
    CHECK(!a.dispatch_inhibited && ma.applies == 0);
    CHECK(motor_backend_init(&a) == MOTOR_BACKEND_RESULT_OK);
    CHECK(motor_backend_init(&b) == MOTOR_BACKEND_RESULT_OK);
    CHECK(!a.status_valid && a.confirmed_state == MOTOR_BACKEND_STATE_UNKNOWN);
    CHECK(motor_backend_init(&a) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_OK && a.status_valid);
    CHECK(motor_backend_apply_request(&a, NULL) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    CHECK(motor_backend_apply_request(&b, &r) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    r.is_valid = false;
    CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    CHECK(ma.applies == 0 && mb.applies == 0 && !a.dispatch_inhibited && a.status_valid);
    r = request(1, 0);
    CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_OK);
    CHECK(ma.applies == 1 && ma.last_duty == 0 && ma.disables == 0 && !a.status_valid);
    ma.state = MOTOR_BACKEND_STATE_ACTIVE;
    CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_OK && a.status_valid);
    CHECK(a.confirmed_state == MOTOR_BACKEND_STATE_ACTIVE);
    CHECK(motor_backend_disable(&a) == MOTOR_BACKEND_RESULT_OK);
    CHECK(!a.status_valid && a.confirmed_state == MOTOR_BACKEND_STATE_ACTIVE);
    ma.state = MOTOR_BACKEND_STATE_DISABLED;
    CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_OK && a.status_valid);
    ma.result = MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
    ma.state = MOTOR_BACKEND_STATE_ACTIVE;
    CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
    CHECK(a.confirmed_state == MOTOR_BACKEND_STATE_DISABLED && !a.status_valid && a.dispatch_inhibited);
    ma.result = MOTOR_BACKEND_RESULT_OK;
    CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_OK);
    CHECK(a.confirmed_state == MOTOR_BACKEND_STATE_ACTIVE && !a.status_valid && a.dispatch_inhibited);
    CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
    CHECK(ma.applies == 1);
    r = request(2, 1000);
    CHECK(motor_backend_apply_request(&b, &r) == MOTOR_BACKEND_RESULT_OK);
    CHECK(mb.applies == 1 && mb.last_duty == 1000 && !b.dispatch_inhibited);
    CHECK(motor_backend_get_status(&b) == MOTOR_BACKEND_RESULT_OK && b.status_valid);
}

static void test_failed_init(void)
{
    motor_backend_context_t a;
    mock_t m = {.result = MOTOR_BACKEND_RESULT_EXECUTION_FAILURE};
    bind_mock(&a, &m, 1);
    CHECK(motor_backend_init(&a) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
    CHECK(a.init_state == MOTOR_BACKEND_INIT_STATE_UNINITIALIZED_CONTEXT && a.dispatch_inhibited);
    m.result = MOTOR_BACKEND_RESULT_OK;
    CHECK(motor_backend_init(&a) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE && m.inits == 1);
    motor_execution_request_t r = request(1, 10);
    CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE && m.applies == 0);
    CHECK(motor_backend_disable(&a) == MOTOR_BACKEND_RESULT_OK && m.disables == 1);
    CHECK(a.dispatch_inhibited && !a.status_valid && a.confirmed_state == MOTOR_BACKEND_STATE_UNKNOWN);
}

static void test_dispatched_failures(void)
{
    /* Separate fresh fixture for each failure path. */
    for (unsigned i = 0; i < 6; ++i) {
        motor_backend_context_t a;
        mock_t m = {.result = MOTOR_BACKEND_RESULT_OK, .state = MOTOR_BACKEND_STATE_DISABLED};
        bind_mock(&a, &m, 1);
        CHECK(motor_backend_init(&a) == MOTOR_BACKEND_RESULT_OK);
        CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_OK && a.status_valid);
        motor_execution_request_t r = request(1, 10);
        if (i == 0) {
            m.result = MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
            CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
        } else if (i == 1) {
            m.result = MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
            CHECK(motor_backend_disable(&a) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
        } else if (i == 2) {
            m.state = MOTOR_BACKEND_STATE_UNKNOWN;
            CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
        } else if (i == 3) {
            m.state = (motor_backend_state_t)99;
            CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
        } else if (i == 4) {
            m.status_error = MOTOR_BACKEND_ERROR_UNSUPPORTED;
            CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
        } else {
            m.result = (motor_backend_result_t)99;
            CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
        }
        CHECK(a.dispatch_inhibited && !a.status_valid && a.confirmed_state == MOTOR_BACKEND_STATE_DISABLED);
        unsigned applies = m.applies;
        m.result = MOTOR_BACKEND_RESULT_OK;
        m.status_error = MOTOR_BACKEND_ERROR_OK;
        m.state = MOTOR_BACKEND_STATE_DISABLED;
        CHECK(motor_backend_disable(&a) == MOTOR_BACKEND_RESULT_OK);
        CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_OK);
        CHECK(a.dispatch_inhibited && !a.status_valid);
        CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE && m.applies == applies);
    }
}

static void test_fault(void)
{
    for (unsigned i = 0; i < 3; ++i) {
        motor_backend_context_t a;
        mock_t m = {.result = MOTOR_BACKEND_RESULT_OK, .state = MOTOR_BACKEND_STATE_DISABLED};
        bind_mock(&a, &m, 1);
        CHECK(motor_backend_init(&a) == MOTOR_BACKEND_RESULT_OK);
        motor_execution_request_t r = request(1, 10);
        if (i == 0) {
            m.result = MOTOR_BACKEND_RESULT_HARDWARE_FAULT;
            CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_HARDWARE_FAULT);
        } else {
            if (i == 1) m.state = MOTOR_BACKEND_STATE_FAULT;
            else m.status_error = MOTOR_BACKEND_ERROR_HARDWARE_FAULT;
            CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_HARDWARE_FAULT);
        }
        CHECK(a.fault_latched && a.dispatch_inhibited && !a.status_valid);
        CHECK(a.confirmed_state == MOTOR_BACKEND_STATE_FAULT);
        m.result = MOTOR_BACKEND_RESULT_OK;
        m.state = MOTOR_BACKEND_STATE_ACTIVE;
        m.status_error = MOTOR_BACKEND_ERROR_OK;
        CHECK(motor_backend_disable(&a) == MOTOR_BACKEND_RESULT_OK && m.disables == 1);
        CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_HARDWARE_FAULT);
        unsigned applies = m.applies;
        CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_HARDWARE_FAULT && m.applies == applies);
        CHECK(a.confirmed_state == MOTOR_BACKEND_STATE_FAULT && !a.status_valid);
    }
}

static void test_missing(void)
{
    motor_backend_context_t c;
    motor_backend_operations_t partial = ops;
    partial.apply_request = NULL;
    CHECK(motor_backend_context_init(&c, 1, 0, NULL, &partial) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    CHECK(motor_backend_init(NULL) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    CHECK(motor_backend_disable(NULL) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    CHECK(motor_backend_get_status(NULL) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    CHECK(motor_backend_apply_request(NULL, NULL) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
}

static void test_stm32(void)
{
    motor_backend_context_t a, b;
    stm32_motor_backend_context_t da = {false}, db = {false};
    const motor_backend_operations_t *s = stm32_motor_backend_get_operations();
    CHECK(motor_backend_context_init(&a, 1, 1, &da, s) == MOTOR_BACKEND_RESULT_OK);
    CHECK(motor_backend_context_init(&b, 2, 1, &db, s) == MOTOR_BACKEND_RESULT_OK);
    CHECK(a.backend_data != b.backend_data);
    CHECK(motor_backend_init(&a) == MOTOR_BACKEND_RESULT_UNSUPPORTED);
    CHECK(motor_backend_init(&b) == MOTOR_BACKEND_RESULT_UNSUPPORTED);
    CHECK(a.init_state != MOTOR_BACKEND_INIT_STATE_OK && b.init_state != MOTOR_BACKEND_INIT_STATE_OK);
    CHECK(a.confirmed_state == MOTOR_BACKEND_STATE_UNKNOWN && b.confirmed_state == MOTOR_BACKEND_STATE_UNKNOWN);
    motor_execution_request_t r = request(1, 100);
    CHECK(a.dispatch_inhibited && b.dispatch_inhibited && !a.status_valid && !b.status_valid);
    CHECK(motor_backend_apply_request(&a, &r) == MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
    CHECK(motor_backend_disable(&a) == MOTOR_BACKEND_RESULT_UNSUPPORTED);
    CHECK(motor_backend_get_status(&a) == MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT);
    CHECK(s->apply_request(&a, &r) == MOTOR_BACKEND_RESULT_UNSUPPORTED);
    CHECK(s->disable(&a) == MOTOR_BACKEND_RESULT_UNSUPPORTED);
    motor_backend_state_t state = MOTOR_BACKEND_STATE_UNKNOWN;
    motor_backend_error_t error = MOTOR_BACKEND_ERROR_OK;
    CHECK(s->get_status(&a, &state, &error) == MOTOR_BACKEND_RESULT_UNSUPPORTED);
    CHECK(state == MOTOR_BACKEND_STATE_UNKNOWN && error == MOTOR_BACKEND_ERROR_OK);
    CHECK(s->init(NULL) == MOTOR_BACKEND_RESULT_INVALID_REQUEST);
}

int main(void)
{
    test_request();
    test_generic();
    test_failed_init();
    test_dispatched_failures();
    test_fault();
    test_missing();
    test_stm32();
    puts("Phase 15B.1 backend host checks passed");
    return EXIT_SUCCESS;
}
