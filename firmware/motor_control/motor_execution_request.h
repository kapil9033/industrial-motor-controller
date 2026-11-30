#ifndef MOTOR_EXECUTION_REQUEST_H
#define MOTOR_EXECUTION_REQUEST_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MOTOR_PHASE_SOURCE = 0,
    MOTOR_PHASE_SINK,
    MOTOR_PHASE_FLOAT
} motor_phase_role_t;

typedef struct {
    uint8_t motor_instance; /* zero is reserved; registry checks assignment later */
    motor_phase_role_t phase_u_role;
    motor_phase_role_t phase_v_role;
    motor_phase_role_t phase_w_role;
    int16_t duty_cycle; /* permille, 0..1000 inclusive */
    bool is_valid;
} motor_execution_request_t;

motor_execution_request_t motor_execution_request_init(void);
bool motor_execution_request_validate(const motor_execution_request_t *request);
/* No Hall/sector or physical phase mapping is inferred. */
motor_execution_request_t motor_execution_request_create(
    uint8_t motor_instance, motor_phase_role_t u, motor_phase_role_t v,
    motor_phase_role_t w, int16_t duty_cycle);

#ifdef __cplusplus
}
#endif
#endif
