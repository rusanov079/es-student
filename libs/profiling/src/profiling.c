#include "profiling/profiling.h"

#include "systime/systime.h"

// секундомеры лежат массивом: прибору их нужно несколько, номер выбирает вызывающий
typedef struct
{
    const char *name;
    uint32_t count;
    uint32_t sum_us;
    uint32_t max_us;
    uint64_t start_us;
    bool used;
} profiling_stopwatch_t;

static profiling_stopwatch_t stopwatches[PROFILING_STOPWATCH_COUNT];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id >= PROFILING_STOPWATCH_COUNT)
    {
        return;
    }

    stopwatches[id].name = name;
    stopwatches[id].used = true;
}

#if PROFILING_ENABLED
void profiling_start(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT || !stopwatches[id].used)
    {
        return;
    }

    stopwatches[id].start_us = systime_us();
}

void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT || !stopwatches[id].used)
    {
        return;
    }

    uint32_t elapsed_us = (uint32_t)(systime_us() - stopwatches[id].start_us);

    stopwatches[id].count++;
    stopwatches[id].sum_us += elapsed_us;

    if (elapsed_us > stopwatches[id].max_us)
    {
        stopwatches[id].max_us = elapsed_us;
    }
}
#endif

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_STOPWATCH_COUNT || !stopwatches[id].used)
    {
        return false;
    }

    result->name = stopwatches[id].name;
    result->count = stopwatches[id].count;
    result->mean_us = 0;
    result->mean_frac = 0;

    if (stopwatches[id].count > 0)
    {
        result->mean_us = stopwatches[id].sum_us / stopwatches[id].count;
        result->mean_frac = (uint32_t)(((uint64_t)(stopwatches[id].sum_us % stopwatches[id].count) * 100)
                                       / stopwatches[id].count);
    }

    result->max_us = stopwatches[id].max_us;
    return true;
}

void profiling_reset(void)
{
    for (uint32_t id = 0; id < PROFILING_STOPWATCH_COUNT; id++)
    {
        stopwatches[id].count = 0;
        stopwatches[id].sum_us = 0;
        stopwatches[id].max_us = 0;
    }
}
