#include "platform/platform.h"

#include "pico/stdlib.h"

// выводы этого прибора: светодиод платы и две кнопки на GP15 и GP14
#define PLATFORM_LED_PIN PICO_DEFAULT_LED_PIN
#define PLATFORM_BUTTON_LED_PIN 15
#define PLATFORM_BUTTON_PERIOD_PIN 14

// вывод каждой кнопки: порядок совпадает с platform_button_t
static const uint PLATFORM_BUTTON_PINS[PLATFORM_BUTTON_COUNT] =
{
    PLATFORM_BUTTON_LED_PIN,
    PLATFORM_BUTTON_PERIOD_PIN,
};

void platform_init(void)
{
    stdio_init_all();

    gpio_init(PLATFORM_LED_PIN);
    gpio_set_dir(PLATFORM_LED_PIN, GPIO_OUT);
    gpio_put(PLATFORM_LED_PIN, false);

    for (uint i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        gpio_init(PLATFORM_BUTTON_PINS[i]);
        gpio_set_dir(PLATFORM_BUTTON_PINS[i], GPIO_IN);
        gpio_pull_up(PLATFORM_BUTTON_PINS[i]);
    }
}

void platform_led_set(bool on)
{
    gpio_put(PLATFORM_LED_PIN, on);
}

bool platform_button_read(platform_button_t button)
{
    // кнопки замыкают вывод на землю: нажата, когда на выводе ноль
    return gpio_get(PLATFORM_BUTTON_PINS[button]) == 0;
}
