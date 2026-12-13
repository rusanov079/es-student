#pragma once

#include <stdbool.h>
#include <stdint.h>

// Число секундомеров задаёт прибор: номера выбирает main.c
#define PROFILING_STOPWATCH_COUNT 5

// результат одного секундомера
typedef struct
{
    const char *name;
    uint32_t count;     // число замеров
    uint32_t mean_us;   // среднее: целая часть, микросекунды
    uint32_t mean_frac; // среднее: сотые доли, 0..99
    uint32_t max_us;    // максимум, микросекунды
} profiling_result_t;

void profiling_stopwatch_init(uint32_t id, const char *name);

void profiling_start(uint32_t id);
void profiling_stop(uint32_t id);

// false — секундомер с таким номером не заведён
bool profiling_get(uint32_t id, profiling_result_t *result);
void profiling_reset(void);

// Ограничение: сумма замеров одного секундомера хранится в 32 битах
// и переполнится через 71 минуту непрерывной работы секундомера.
