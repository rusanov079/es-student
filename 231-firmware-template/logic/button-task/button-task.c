#include "button-task/button-task.h"

#include <stddef.h>

#include "platform/platform.h"
#include "systime/systime.h"

// дребезг контакта длится несколько миллисекунд, порог берем с запасом
#define BUTTON_DEBOUNCE_US 20000

typedef enum {
    BUTTON_STATE_RELEASED,
    BUTTON_STATE_PRESS_QUERY,
    BUTTON_STATE_PRESSED,
    BUTTON_STATE_RELEASE_QUERY,
} button_state_t;

static button_state_t button_state;
static uint32_t press_count;
static uint64_t level_changed_us;
static button_task_callback_t on_press_callback;

void button_task_init(button_task_callback_t on_press)
{
    button_state = BUTTON_STATE_RELEASED;
    press_count = 0;
    on_press_callback = on_press;
}

void button_task_handle(void)
{
    // уровень и часы читаются один раз за вызов
    bool pressed = platform_button_read();
    uint64_t now_us = systime_us();

    switch (button_state)
    {
    case BUTTON_STATE_RELEASED:
        if (pressed)
        {
            level_changed_us = now_us;
            button_state = BUTTON_STATE_PRESS_QUERY;
        }
        break;

    case BUTTON_STATE_PRESS_QUERY:
        if (!pressed)
        {
            // уровень вернулся раньше порога: это был дребезг
            button_state = BUTTON_STATE_RELEASED;
        }
        else if (now_us - level_changed_us >= BUTTON_DEBOUNCE_US)
        {
            // нажатие подтвердилось: одно нажатие дает один счет и один переход
            press_count++;
            if (on_press_callback != NULL)
            {
                on_press_callback();
            }
            button_state = BUTTON_STATE_PRESSED;
        }
        break;

    case BUTTON_STATE_PRESSED:
        if (!pressed)
        {
            level_changed_us = now_us;
            button_state = BUTTON_STATE_RELEASE_QUERY;
        }
        break;

    case BUTTON_STATE_RELEASE_QUERY:
        if (pressed)
        {
            // дребезг при отпускании: кнопка снова считается нажатой
            button_state = BUTTON_STATE_PRESSED;
        }
        else if (now_us - level_changed_us >= BUTTON_DEBOUNCE_US)
        {
            button_state = BUTTON_STATE_RELEASED;
        }
        break;
    }
}

bool button_task_is_pressed(void)
{
    // нажата и в «нажата», и в «отпускание?», пока отпускание не подтвердилось
    return button_state == BUTTON_STATE_PRESSED || button_state == BUTTON_STATE_RELEASE_QUERY;
}

uint32_t button_task_get_press_count(void)
{
    return press_count;
}
