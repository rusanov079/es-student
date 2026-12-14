// button-task.h: задача кнопок, подавление дребезга и счёт нажатий
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "platform/platform.h"

// функция, которую задача вызывает на нажатие
typedef void (*button_task_callback_t)(void);

// on_press: короткое нажатие, on_long_press: удержание дольше секунды (может быть NULL)
void button_task_init(platform_button_t button, button_task_callback_t on_press,
                      button_task_callback_t on_long_press);
void button_task_handle(void);

bool button_task_is_pressed(platform_button_t button);
uint32_t button_task_get_press_count(platform_button_t button);
