#ifndef STM32_MOTOR_BACKEND_H
#define STM32_MOTOR_BACKEND_H

#include "motor_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Caller-owned placeholder, deliberately contains no hardware configuration. */
typedef struct {
    bool reserved;
} stm32_motor_backend_context_t;

/* Returns a non-actuating operations table. All callbacks fail closed. */
const motor_backend_operations_t *stm32_motor_backend_get_operations(void);

#ifdef __cplusplus
}
#endif
#endif
