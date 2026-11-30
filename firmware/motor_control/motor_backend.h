/*
* Motor backend interface
*
* Copyright (c) [Year] [Author]
*
* Licensed under the [License] license.
*
*/

#include <stdint.h>
#include "motor_control.h"

// Define operation result enum
typedef enum {
    MOTOR_BACKEND_RESULT_OK,
    MOTOR_BACKEND_RESULT_INVALID_REQUEST,
    MOTOR_BACKEND_RESULT_UNINITIALIZED_CONTEXT,
    MOTOR_BACKEND_RESULT_EXECUTION_FAILURE,
    MOTOR_BACKEND_RESULT_HARDWARE_FAULT
} motor_backend_result_t;

// Define confirmed motor state enum
typedef enum {
    MOTOR_BACKEND_STATE_UNKNOWN,
    MOTOR_BACKEND_STATE_DISABLED,
    MOTOR_BACKEND_STATE_ACTIVE,
    MOTOR_BACKEND_STATE_FAULT
} motor_backend_state_t;

// Define initialization state enum
typedef enum {
    MOTOR_BACKEND_INIT_STATE_OK,
    MOTOR_BACKEND_INIT_STATE_INVALID_REQUEST,
    MOTOR_BACKEND_INIT_STATE_UNINITIALIZED_CONTEXT
} motor_backend_init_state_t;

// Define detailed error enum
typedef enum {
    MOTOR_BACKEND_ERROR_OK,
    MOTOR_BACKEND_ERROR_INVALID_REQUEST,
    MOTOR_BACKEND_ERROR_UNINITIALIZED_CONTEXT,
    MOTOR_BACKEND_ERROR_EXECUTION_FAILURE,
    MOTOR_BACKEND_ERROR_HARDWARE_FAULT
} motor_backend_error_t;

// Define motor backend context structure
typedef struct {
    uint8_t motor_id;
    uint8_t controller_id;
    motor_backend_init_state_t init_state;
    motor_backend_state_t confirmed_state;
    motor_backend_result_t last_operation_result;
    motor_backend_error_t last_error;
    void* backend_data;
    const motor_backend_operations_t* operations;
} motor_backend_context_t;

// Define motor backend operations structure
typedef struct {
    motor_backend_result_t (*init)(motor_backend_context_t* context);
    motor_backend_result_t (*apply_request)(motor_backend_context_t* context);
    motor_backend_result_t (*disable)(motor_backend_context_t* context);
    motor_backend_result_t (*get_status)(motor_backend_context_t* context);
} motor_backend_operations_t;

// Define motor backend interface
void motor_backend_init(motor_backend_context_t* context);
void motor_backend_apply_request(motor_backend_context_t* context);
void motor_backend_disable(motor_backend_context_t* context);
void motor_backend_get_status(motor_backend_context_t* context);
