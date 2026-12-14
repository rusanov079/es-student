#include "button-task.h"

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "systime/systime.h"

#include "led-task.h"

// кнопка между GP15 и землей: нажатая замыкает вывод на ноль
#define BUTTON_PIN 15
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

static bool button_level_pressed(void)
{
    return gpio_get(BUTTON_PIN) == 0;
}

void button_task_init(void)
{
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    button_state = BUTTON_STATE_RELEASED;
    press_count = 0;
}

void button_task_handle(void)
{
    // уровень и часы читаются один раз за вызов
    bool pressed = button_level_pressed();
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
            led_task_next_state();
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
