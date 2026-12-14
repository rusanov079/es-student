#include "button-task/button-task.h"

#include <stddef.h>

#include "systime/systime.h"

// дребезг контакта длится несколько миллисекунд, порог берем с запасом
#define BUTTON_DEBOUNCE_US 20000
// удержание дольше секунды считается долгим нажатием
#define BUTTON_LONG_PRESS_US 1000000

typedef enum {
    BUTTON_STATE_RELEASED,
    BUTTON_STATE_PRESS_QUERY,
    BUTTON_STATE_PRESSED,
    BUTTON_STATE_RELEASE_QUERY,
} button_state_t;

// у каждой кнопки своя машина: состояние, счёт нажатий и две функции
static button_state_t button_state[PLATFORM_BUTTON_COUNT];
static uint32_t press_count[PLATFORM_BUTTON_COUNT];
static uint64_t level_changed_us[PLATFORM_BUTTON_COUNT];
static uint64_t pressed_at_us[PLATFORM_BUTTON_COUNT];
static bool long_reported[PLATFORM_BUTTON_COUNT];
static button_task_callback_t on_press_callback[PLATFORM_BUTTON_COUNT];
static button_task_callback_t on_long_press_callback[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t button, button_task_callback_t on_press,
                      button_task_callback_t on_long_press)
{
    button_state[button] = BUTTON_STATE_RELEASED;
    press_count[button] = 0;
    long_reported[button] = false;
    on_press_callback[button] = on_press;
    on_long_press_callback[button] = on_long_press;
}

static void button_task_handle_one(platform_button_t button)
{
    // уровень и часы читаются один раз за вызов
    bool pressed = platform_button_read(button);
    uint64_t now_us = systime_us();

    switch (button_state[button])
    {
    case BUTTON_STATE_RELEASED:
        if (pressed)
        {
            level_changed_us[button] = now_us;
            button_state[button] = BUTTON_STATE_PRESS_QUERY;
        }
        break;

    case BUTTON_STATE_PRESS_QUERY:
        if (!pressed)
        {
            // уровень вернулся раньше порога: это был дребезг
            button_state[button] = BUTTON_STATE_RELEASED;
        }
        else if (now_us - level_changed_us[button] >= BUTTON_DEBOUNCE_US)
        {
            // нажатие подтвердилось: считаем его и запоминаем момент
            press_count[button]++;
            pressed_at_us[button] = now_us;
            long_reported[button] = false;
            button_state[button] = BUTTON_STATE_PRESSED;

            // у кнопки нет долгого действия: сообщаем о нажатии сразу
            if (on_long_press_callback[button] == NULL
                && on_press_callback[button] != NULL)
            {
                on_press_callback[button]();
            }
        }
        break;

    case BUTTON_STATE_PRESSED:
        if (!pressed)
        {
            level_changed_us[button] = now_us;
            button_state[button] = BUTTON_STATE_RELEASE_QUERY;
        }
        else if (!long_reported[button]
                 && now_us - pressed_at_us[button] >= BUTTON_LONG_PRESS_US)
        {
            // удержание дольше секунды: о долгом нажатии сообщаем один раз
            long_reported[button] = true;
            if (on_long_press_callback[button] != NULL)
            {
                on_long_press_callback[button]();
            }
        }
        break;

    case BUTTON_STATE_RELEASE_QUERY:
        if (pressed)
        {
            // дребезг при отпускании: кнопка снова считается нажатой
            button_state[button] = BUTTON_STATE_PRESSED;
        }
        else if (now_us - level_changed_us[button] >= BUTTON_DEBOUNCE_US)
        {
            button_state[button] = BUTTON_STATE_RELEASED;

            // короткое нажатие сообщается при отпускании, если долгого не было
            if (on_long_press_callback[button] != NULL
                && !long_reported[button]
                && on_press_callback[button] != NULL)
            {
                on_press_callback[button]();
            }
        }
        break;
    }
}

void button_task_handle(void)
{
    // обходим все кнопки платы: у каждой своя машина, состояния независимы
    for (uint32_t button = 0; button < PLATFORM_BUTTON_COUNT; button++)
    {
        button_task_handle_one((platform_button_t)button);
    }
}

bool button_task_is_pressed(platform_button_t button)
{
    // нажата и в «нажата», и в «отпускание?», пока отпускание не подтвердилось
    return button_state[button] == BUTTON_STATE_PRESSED
        || button_state[button] == BUTTON_STATE_RELEASE_QUERY;
}

uint32_t button_task_get_press_count(platform_button_t button)
{
    return press_count[button];
}
