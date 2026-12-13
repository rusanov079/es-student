#pragma once

#include <stdbool.h>
#include <stdint.h>

// false — расчёт уже идёт, запуск отклонён
bool pi_task_start(uint32_t terms);
void pi_task_handle(void);

// false — результата ещё нет; иначе записывает значение и время расчёта
bool pi_task_get_result(double *value, uint32_t *time_ms);

// идёт ли расчёт прямо сейчас
bool pi_task_is_running(void);
