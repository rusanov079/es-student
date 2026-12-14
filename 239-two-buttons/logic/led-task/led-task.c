#include "led-task/led-task.h"

#include "platform/platform.h"
#include "systime/systime.h"

// периоды мигания по кругу: их перебирает вторая кнопка
static const uint32_t led_periods_ms[] = {250, 500, 1000};
#define LED_PERIOD_COUNT (sizeof(led_periods_ms) / sizeof(led_periods_ms[0]))

// состояние задачи: внутреннее связывание, только для этого файла
static led_state_t led_state;
static uint64_t half_period_us;
static uint64_t last_toggle_us;
static bool led_on;

static void led_set(bool on)
{
    led_on = on;
    platform_led_set(on);
}

void led_task_init(void)
{
    led_task_set_period_ms(1000);
    led_task_set_state(LED_STATE_BLINK);
}

void led_task_set_state(led_state_t state)
{
    led_state = state;

    // действие при входе: выполняется один раз, в момент перехода
    switch (led_state)
    {
    case LED_STATE_OFF:
        led_set(false);
        break;
    case LED_STATE_ON:
        led_set(true);
        break;
    case LED_STATE_BLINK:
        // метка в прошлом: первое переключение случится сразу
        last_toggle_us = 0;
        break;
    }
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

void led_task_handle(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
    case LED_STATE_ON:
        // светодиод установлен при входе в состояние, делать нечего
        break;
    case LED_STATE_BLINK:
        if (systime_period_elapsed(&last_toggle_us, half_period_us))
        {
            led_set(!led_on);
        }
        break;
    }
}

bool led_task_set_period_ms(uint32_t period_ms)
{
    // с нулевым полупериодом светодиод переключался бы каждую итерацию
    if (period_ms == 0)
    {
        return false;
    }

    half_period_us = (uint64_t)period_ms * 1000 / 2;
    return true;
}

uint32_t led_task_get_period_ms(void)
{
    return (uint32_t)(half_period_us * 2 / 1000);
}

void led_task_next_state(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
        led_task_set_state(LED_STATE_ON);
        break;
    case LED_STATE_ON:
        led_task_set_state(LED_STATE_BLINK);
        break;
    case LED_STATE_BLINK:
        led_task_set_state(LED_STATE_OFF);
        break;
    }
}

void led_task_next_period(void)
{
    uint32_t period_ms = led_task_get_period_ms();

    // ищем текущий период в круге: следующий за ним станет новым
    for (uint32_t i = 0; i < LED_PERIOD_COUNT; i++)
    {
        if (period_ms == led_periods_ms[i])
        {
            led_task_set_period_ms(led_periods_ms[(i + 1) % LED_PERIOD_COUNT]);
            return;
        }
    }

    // период задан командой вне круга: начинаем круг сначала
    led_task_set_period_ms(led_periods_ms[0]);
}

void led_task_blink(void)
{
    led_task_set_state(LED_STATE_BLINK);
}
