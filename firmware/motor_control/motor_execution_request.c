#include "motor_execution_request.h"
#include <stddef.h>

motor_execution_request_t motor_execution_request_init(void)
{
    return (motor_execution_request_t){
        0, MOTOR_PHASE_FLOAT, MOTOR_PHASE_FLOAT, MOTOR_PHASE_FLOAT, 0, false
    };
}

bool motor_execution_request_validate(const motor_execution_request_t *request)
{
    if (request == NULL || !request->is_valid || request->motor_instance == 0 ||
        request->duty_cycle < 0 || request->duty_cycle > 1000) {
        return false;
    }
    const motor_phase_role_t roles[] = {
        request->phase_u_role, request->phase_v_role, request->phase_w_role
    };
    unsigned source = 0, sink = 0, floating = 0;
    for (unsigned i = 0; i < 3; ++i) {
        switch (roles[i]) {
        case MOTOR_PHASE_SOURCE: ++source; break;
        case MOTOR_PHASE_SINK: ++sink; break;
        case MOTOR_PHASE_FLOAT: ++floating; break;
        default: return false;
        }
    }
    return source == 1 && sink == 1 && floating == 1;
}

motor_execution_request_t motor_execution_request_create(
    uint8_t motor_instance, motor_phase_role_t u, motor_phase_role_t v,
    motor_phase_role_t w, int16_t duty_cycle)
{
    motor_execution_request_t request = {motor_instance, u, v, w, duty_cycle, true};
    return motor_execution_request_validate(&request)
        ? request : motor_execution_request_init();
}
