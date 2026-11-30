#ifndef MOTOR_BACKEND_H
#define MOTOR_BACKEND_H

#include "motor_execution_request.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MOTOR_BACKEND_RESULT_OK,
    MOTOR_BACKEND_RESULT_INVALID_REQUEST,
    MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT,
    MOTOR_BACKEND_RESULT_EXECUTION_FAILURE,
    MOTOR_BACKEND_RESULT_HARDWARE_FAULT,
    MOTOR_BACKEND_RESULT_UNSUPPORTED
} motor_backend_result_t;

typedef enum {
    MOTOR_BACKEND_STATE_UNKNOWN,
    MOTOR_BACKEND_STATE_DISABLED,
    MOTOR_BACKEND_STATE_ACTIVE,
    MOTOR_BACKEND_STATE_FAULT
} motor_backend_state_t;

typedef enum {
    MOTOR_BACKEND_INIT_STATE_UNINITIALIZED_CONTEXT = 0,
    MOTOR_BACKEND_INIT_STATE_OK
} motor_backend_init_state_t;

/* Operation error is separate from the last confirmed state. */
typedef enum {
    MOTOR_BACKEND_ERROR_OK,
    MOTOR_BACKEND_ERROR_INVALID_REQUEST,
    MOTOR_BACKEND_ERROR_UNINITIALIZED_CONTEXT,
    MOTOR_BACKEND_ERROR_EXECUTION_FAILURE,
    MOTOR_BACKEND_ERROR_HARDWARE_FAULT,
    MOTOR_BACKEND_ERROR_UNSUPPORTED
} motor_backend_error_t;

typedef struct motor_backend_context motor_backend_context_t;

typedef struct {
    motor_backend_result_t (*init)(motor_backend_context_t *context);
    motor_backend_result_t (*apply_request)(motor_backend_context_t *context,
                                           const motor_execution_request_t *request);
    motor_backend_result_t (*disable)(motor_backend_context_t *context);
    motor_backend_result_t (*get_status)(motor_backend_context_t *context,
                                        motor_backend_state_t *state,
                                        motor_backend_error_t *error);
} motor_backend_operations_t;

struct motor_backend_context {
    uint8_t motor_id;
    uint8_t controller_id;
    motor_backend_init_state_t init_state;
    motor_backend_state_t confirmed_state;
    motor_backend_result_t last_operation_result;
    motor_backend_error_t last_error;
    bool fault_latched;
    bool status_valid;       /* local observation validity, not electrical proof */
    bool dispatch_inhibited; /* sticky until lifetime ends; no recovery API */
    void *backend_data;
    const motor_backend_operations_t *operations;
};

/* Caller owns storage and serializes access. Configure fresh storage only;
 * this is not a fault reset or a physical disable. Callbacks must not mutate
 * generic lifecycle/state fields. They may update their own backend_data.
 * disable must tolerate partial initialization. On callback failure, status
 * outputs are untrusted; report hardware faults via the result code. */
motor_backend_result_t motor_backend_context_init(
    motor_backend_context_t *context, uint8_t motor_id, uint8_t controller_id,
    void *backend_data, const motor_backend_operations_t *operations);
motor_backend_result_t motor_backend_init(motor_backend_context_t *context);
motor_backend_result_t motor_backend_apply_request(motor_backend_context_t *context,
                                                   const motor_execution_request_t *request);
motor_backend_result_t motor_backend_disable(motor_backend_context_t *context);
/* Successful known status updates the observation; a dispatched operation
 * invalidates previous status. Fault or uncertain execution latches inhibit.
 * Disable remains callable on a bound context. No reset/rearm API. */
motor_backend_result_t motor_backend_get_status(motor_backend_context_t *context);

#ifdef __cplusplus
}
#endif
#endif
