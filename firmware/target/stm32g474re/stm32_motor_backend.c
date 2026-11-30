#include "stm32_motor_backend.h"
#include <stddef.h>

static motor_backend_result_t unavailable(motor_backend_context_t *context)
{
    return context == NULL || context->backend_data == NULL
        ? MOTOR_BACKEND_RESULT_INVALID_REQUEST : MOTOR_BACKEND_RESULT_UNSUPPORTED;
}

static motor_backend_result_t stm32_motor_backend_init(motor_backend_context_t *context)
{
    return unavailable(context);
}

static motor_backend_result_t stm32_motor_backend_apply_request(
    motor_backend_context_t *context, const motor_execution_request_t *request)
{
    if (request == NULL) return MOTOR_BACKEND_RESULT_INVALID_REQUEST;
    return unavailable(context);
}

static motor_backend_result_t stm32_motor_backend_disable(motor_backend_context_t *context)
{
    return unavailable(context);
}

static motor_backend_result_t stm32_motor_backend_get_status(
    motor_backend_context_t *context, motor_backend_state_t *state, motor_backend_error_t *error)
{
    if (state == NULL || error == NULL) return MOTOR_BACKEND_RESULT_INVALID_REQUEST;
    /* On failure, leave output parameters unchanged. */
    return unavailable(context);
}

static const motor_backend_operations_t operations = {
    stm32_motor_backend_init,
    stm32_motor_backend_apply_request,
    stm32_motor_backend_disable,
    stm32_motor_backend_get_status
};

const motor_backend_operations_t *stm32_motor_backend_get_operations(void)
{
    return &operations;
}
