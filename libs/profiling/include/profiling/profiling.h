#pragma once

#include <stdint.h>
#include <stdbool.h>

// по умолчанию профилирование включено
#ifndef PROFILING_ENABLED
#define PROFILING_ENABLED 1
#endif

#ifndef PROFILING_STOPWATCH_NUMBER
#define PROFILING_STOPWATCH_NUMBER 8
#endif

// тип структуры для выдачи результато от личается от структуры хранящей значения расчётов
typedef struct {
    const char *name;
    uint32_t cycles;
    float    avg_us;
    uint32_t max_us;
} profiling_result_t;

void profiling_stopwatch_init(uint32_t id, const char *name);

#if PROFILING_ENABLED
void profiling_start(uint32_t id);
void profiling_stop(uint32_t id);
#else
// профилирование выключено: вызовы ничего не делают
#define profiling_start(id) ((void)0)
#define profiling_stop(id) ((void)0)
#endif

// false — секундомер с таким номером не заведён
bool profiling_get(uint32_t id, profiling_result_t *result);
void profiling_reset(void);

