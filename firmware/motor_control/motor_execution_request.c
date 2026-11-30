/*
* Motor execution request module
*
* Copyright (c) [Year] [Author]
*
* Licensed under the [License] license.
*
*/

#include <stdint.h>
#include "motor_control.h"

// Define motor execution request structure
typedef struct {
    uint8_t motor_instance;
    uint8_t phase_u_role;
    uint8_t phase_v_role;
    uint8_t phase_w_role;
    int16_t duty_cycle;
    bool is_valid;
} motor_execution_request_t;

// Function to initialize motor execution request
motor_execution_request_t motor_execution_request_init(void) {
    motor_execution_request_t request;
    request.motor_instance = 0;
    request.phase_u_role = ROLE_FLOAT;
    request.phase_v_role = ROLE_FLOAT;
    request.phase_w_role = ROLE_FLOAT;
    request.duty_cycle = 0;
    request.is_valid = false;
    return request;
}

// Function to validate motor execution request
bool motor_execution_request_validate(const motor_execution_request_t *request) {
    if (!request->is_valid) {
        return false;
    }
    if (request->motor_instance == 0) {
        return false;
    }
    if ((request->phase_u_role != ROLE_SOURCE && request->phase_u_role != ROLE_SINK && request->phase_u_role != ROLE_FLOAT) ||
        (request->phase_v_role != ROLE_SOURCE && request->phase_v_role != ROLE_SINK && request->phase_v_role != ROLE_FLOAT) ||
        (request->phase_w_role != ROLE_SOURCE && request->phase_w_role != ROLE_SINK && request->phase_w_role != ROLE_FLOAT)) {
        return false;
    }
    if (request->duty_cycle < 0 || request->duty_cycle > 1000) {
        return false;
    }
    return true;
}

// Function to convert commutation command and duty-cycle to motor execution request
motor_execution_request_t motor_execution_request_from_commutation_command(const commutation_command_t *command, int16_t duty_cycle) {
    motor_execution_request_t request;
    if (command == NULL) {
        return (motor_execution_request_t){.motor_instance = 0, .phase_u_role = ROLE_FLOAT, .phase_v_role = ROLE_FLOAT, .phase_w_role = ROLE_FLOAT, .duty_cycle = 0, .is_valid = false};
    }
    request.motor_instance = 0;
    request.phase_u_role = command->phase_u;
    request.phase_v_role = command->phase_v;
    request.phase_w_role = command->phase_w;
    request.duty_cycle = duty_cycle;
    request.is_valid = true;
    return request;
}