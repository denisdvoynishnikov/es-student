// led-task.h — задача светодиода: выключен, горит или мигает
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define PI_DEFAULT_TERMS 1000000

typedef enum {
    PI_CALC_IDLE,
    PI_CALC_RUNNING,
    PI_CALC_READY,
} pi_calc_state_t;

void pi_task_init(void);
bool pi_task_start(uint32_t terms);
void pi_task_handle(void);
bool pi_task_get_result(double *result, uint32_t *time_ms);
pi_calc_state_t pi_task_get_state(void);