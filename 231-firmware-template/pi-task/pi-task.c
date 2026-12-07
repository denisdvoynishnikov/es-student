#include "pi-task.h"

#include "pico/stdlib.h"

#include <stdint.h>
#include <stdbool.h>

#include "log.h"

// член ряда стоит около 585 тактов, при 125 МГц это 4,7 мкс;
// 100 членов — около 0,5 мс на вызов обработчика
#define PI_TERMS_PER_CALL 100

// Состояние расчёта: должно пережить возврат из обработчика
static pi_calc_state_t pi_calc_state;
static uint64_t pi_calc_tic_us;
static uint64_t pi_calc_toc_us;

static int pi_k;
static int pi_n;
static double pi_sum;
static double pi_sign;
static double pi_result;

void pi_task_init(void)
{
    pi_calc_state = PI_CALC_IDLE;
}

bool pi_task_start(uint32_t terms)
{
    if (pi_calc_state == PI_CALC_RUNNING)
    {
        return false;
    }

    pi_n = terms;
    pi_k = 0;
    pi_sum = 0.0;
    pi_sign = 1.0;

    pi_calc_state = PI_CALC_RUNNING;
    pi_calc_tic_us = time_us_64();
    return true;
}

void pi_task_handle(void)
{
    if (pi_calc_state != PI_CALC_RUNNING) {
        return;
    }

    // Очередная порция членов ряда, но не дальше последнего
    int end = (pi_n - pi_k) > PI_TERMS_PER_CALL ? PI_TERMS_PER_CALL : (pi_n - pi_k);
    
    for (uint i = 0; i < end; i++) {
        pi_sum += pi_sign / (2.0 * pi_k++ + 1.0);
        pi_sign = -pi_sign;
    }

    if (pi_k == pi_n) {
        pi_result = 4.0 * pi_sum;
        pi_calc_state = PI_CALC_READY;
        pi_calc_toc_us = time_us_64();
    }
}

// Готов ли результат: если да, записать его по указателю
bool pi_task_get_result(double *result, uint32_t *time_ms)
{
    if (pi_calc_state != PI_CALC_READY) {
        return false;
    }
    *result = pi_result;
    *time_ms = (uint32_t)((pi_calc_toc_us - pi_calc_tic_us)/1000);
    return true;
}

pi_calc_state_t pi_task_get_state(void)
{
    return pi_calc_state;
}