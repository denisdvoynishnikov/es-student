#include "profiling/profiling.h"

#include <stdio.h>

#include "pico/stdlib.h"

typedef struct {
    const char *name;
    uint32_t cycles;
    uint32_t tic_us;
    uint32_t sum_us;
    uint32_t max_us;
} profiling_stopwatch_t;

static profiling_stopwatch_t stopwatch[PROFILING_STOPWATCH_NUMBER];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id < PROFILING_STOPWATCH_NUMBER)
    {
        stopwatch[id] = (profiling_stopwatch_t) {.name = name};
    }
}

#if PROFILING_ENABLED
void profiling_start(uint32_t id)
{
    if (id < PROFILING_STOPWATCH_NUMBER && stopwatch[id].name != NULL)
    {
        stopwatch[id].tic_us = time_us_32();
    }
}

void profiling_stop(uint32_t id)
{
    uint32_t toc_us = time_us_32();

    if (id < PROFILING_STOPWATCH_NUMBER && stopwatch[id].name != NULL)
    {
        toc_us -= stopwatch[id].tic_us;
        stopwatch[id].sum_us += toc_us;
        stopwatch[id].max_us = toc_us > stopwatch[id].max_us ? toc_us : stopwatch[id].max_us;
        stopwatch[id].cycles++;
    }
}
#endif

// false — секундомер с таким номером не заведён
bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id < PROFILING_STOPWATCH_NUMBER && stopwatch[id].name != NULL)
    {
        result->name = stopwatch[id].name;
        result->cycles = stopwatch[id].cycles;
        result->avg_us = stopwatch[id].cycles > 0 ? (float)stopwatch[id].sum_us / stopwatch[id].cycles : 0.0f;
        result->max_us = stopwatch[id].max_us;
        return true;
    }
    else
    {
        return false;
    }
}
void profiling_reset(void)
{
    for (int id = 0; id < PROFILING_STOPWATCH_NUMBER; id++)
    {
        stopwatch[id].cycles = 0;
        stopwatch[id].sum_us = 0;
        stopwatch[id].max_us = 0;
    }
}