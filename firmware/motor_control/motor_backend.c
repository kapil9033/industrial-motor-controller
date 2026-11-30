#include "motor_backend.h"
#include <stddef.h>

static motor_backend_result_t record(motor_backend_context_t *context,
                                     motor_backend_result_t result)
{
    if (context == NULL) return MOTOR_BACKEND_RESULT_INVALID_REQUEST;
    switch (result) {
    case MOTOR_BACKEND_RESULT_OK: context->last_error = MOTOR_BACKEND_ERROR_OK; break;
    case MOTOR_BACKEND_RESULT_INVALID_REQUEST: context->last_error = MOTOR_BACKEND_ERROR_INVALID_REQUEST; break;
    case MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT: context->last_error = MOTOR_BACKEND_ERROR_UNINITIALIZED_CONTEXT; break;
    case MOTOR_BACKEND_RESULT_HARDWARE_FAULT:
        context->last_error = MOTOR_BACKEND_ERROR_HARDWARE_FAULT;
        context->fault_latched = true;
        context->dispatch_inhibited = true;
        context->status_valid = false;
        context->confirmed_state = MOTOR_BACKEND_STATE_FAULT;
        break;
    case MOTOR_BACKEND_RESULT_UNSUPPORTED: context->last_error = MOTOR_BACKEND_ERROR_UNSUPPORTED; break;
    default:
        result = MOTOR_BACKEND_RESULT_EXECUTION_FAILURE;
        context->last_error = MOTOR_BACKEND_ERROR_EXECUTION_FAILURE;
        break;
    }
    context->last_operation_result = result;
    return result;
}

static motor_backend_result_t dispatched(motor_backend_context_t *context,
                                         motor_backend_result_t result)
{
    result = record(context, result);
    if (result != MOTOR_BACKEND_RESULT_OK) {
        context->status_valid = false;
        context->dispatch_inhibited = true;
    }
    return result;
}

motor_backend_result_t motor_backend_context_init(
    motor_backend_context_t *context, uint8_t motor_id, uint8_t controller_id,
    void *backend_data, const motor_backend_operations_t *operations)
{
    if (context == NULL) return MOTOR_BACKEND_RESULT_INVALID_REQUEST;
    *context = (motor_backend_context_t){0};
    context->confirmed_state = MOTOR_BACKEND_STATE_UNKNOWN;
    if (motor_id == 0 || operations == NULL || operations->init == NULL ||
        operations->apply_request == NULL || operations->disable == NULL ||
        operations->get_status == NULL) {
        return record(context, MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    }
    context->motor_id = motor_id;
    context->controller_id = controller_id;
    context->backend_data = backend_data;
    context->operations = operations;
    return record(context, MOTOR_BACKEND_RESULT_OK);
}

static motor_backend_result_t check_bound(motor_backend_context_t *context)
{
    if (context == NULL || context->motor_id == 0 || context->operations == NULL)
        return record(context, MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    return MOTOR_BACKEND_RESULT_OK;
}

static motor_backend_result_t check_dispatch(motor_backend_context_t *context)
{
    if (context->fault_latched) return record(context, MOTOR_BACKEND_RESULT_HARDWARE_FAULT);
    if (context->dispatch_inhibited) return record(context, MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
    return MOTOR_BACKEND_RESULT_OK;
}

motor_backend_result_t motor_backend_init(motor_backend_context_t *context)
{
    motor_backend_result_t result = check_bound(context);
    if (result != MOTOR_BACKEND_RESULT_OK) return result;
    result = check_dispatch(context);
    if (result != MOTOR_BACKEND_RESULT_OK) return result;
    if (context->init_state == MOTOR_BACKEND_INIT_STATE_OK)
        return record(context, MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    context->status_valid = false;
    if (context->operations->init == NULL)
        return dispatched(context, MOTOR_BACKEND_RESULT_UNSUPPORTED);
    result = dispatched(context, context->operations->init(context));
    context->init_state = result == MOTOR_BACKEND_RESULT_OK
        ? MOTOR_BACKEND_INIT_STATE_OK : MOTOR_BACKEND_INIT_STATE_UNINITIALIZED_CONTEXT;
    return result;
}

motor_backend_result_t motor_backend_apply_request(motor_backend_context_t *context,
                                                   const motor_execution_request_t *request)
{
    motor_backend_result_t result = check_bound(context);
    if (result != MOTOR_BACKEND_RESULT_OK) return result;
    result = check_dispatch(context);
    if (result != MOTOR_BACKEND_RESULT_OK) return result;
    if (context->init_state != MOTOR_BACKEND_INIT_STATE_OK)
        return record(context, MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT);
    if (!motor_execution_request_validate(request) || request->motor_instance != context->motor_id)
        return record(context, MOTOR_BACKEND_RESULT_INVALID_REQUEST);
    context->status_valid = false;
    if (context->operations->apply_request == NULL)
        return dispatched(context, MOTOR_BACKEND_RESULT_UNSUPPORTED);
    return dispatched(context, context->operations->apply_request(context, request));
}

motor_backend_result_t motor_backend_disable(motor_backend_context_t *context)
{
    motor_backend_result_t result = check_bound(context);
    if (result != MOTOR_BACKEND_RESULT_OK) return result;
    context->status_valid = false;
    if (context->operations->disable == NULL)
        return dispatched(context, MOTOR_BACKEND_RESULT_UNSUPPORTED);
    return dispatched(context, context->operations->disable(context));
}

motor_backend_result_t motor_backend_get_status(motor_backend_context_t *context)
{
    motor_backend_result_t result = check_bound(context);
    if (result != MOTOR_BACKEND_RESULT_OK) return result;
    if (context->init_state != MOTOR_BACKEND_INIT_STATE_OK)
        return record(context, MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT);
    context->status_valid = false;
    if (context->operations->get_status == NULL)
        return dispatched(context, MOTOR_BACKEND_RESULT_UNSUPPORTED);
    motor_backend_state_t state = MOTOR_BACKEND_STATE_UNKNOWN;
    motor_backend_error_t error = MOTOR_BACKEND_ERROR_OK;
    result = context->operations->get_status(context, &state, &error);
    if (result != MOTOR_BACKEND_RESULT_OK) return dispatched(context, result);
    if (state == MOTOR_BACKEND_STATE_FAULT || error == MOTOR_BACKEND_ERROR_HARDWARE_FAULT ||
        context->fault_latched)
        return dispatched(context, MOTOR_BACKEND_RESULT_HARDWARE_FAULT);
    if (error != MOTOR_BACKEND_ERROR_OK ||
        (state != MOTOR_BACKEND_STATE_DISABLED && state != MOTOR_BACKEND_STATE_ACTIVE))
        return dispatched(context, MOTOR_BACKEND_RESULT_EXECUTION_FAILURE);
    context->confirmed_state = state;
    context->status_valid = !context->dispatch_inhibited;
    return record(context, MOTOR_BACKEND_RESULT_OK);
}
