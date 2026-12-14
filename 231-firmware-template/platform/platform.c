#include "platform/platform.h"

#include "pico/stdlib.h"

// выводы этого прибора: светодиод платы и кнопка на GP15
#define PLATFORM_LED_PIN PICO_DEFAULT_LED_PIN
#define PLATFORM_BUTTON_PIN 15

void platform_init(void)
{
    stdio_init_all();

    gpio_init(PLATFORM_LED_PIN);
    gpio_set_dir(PLATFORM_LED_PIN, GPIO_OUT);
    gpio_put(PLATFORM_LED_PIN, false);

    gpio_init(PLATFORM_BUTTON_PIN);
    gpio_set_dir(PLATFORM_BUTTON_PIN, GPIO_IN);
    gpio_pull_up(PLATFORM_BUTTON_PIN);
}

void platform_led_set(bool on)
{
    gpio_put(PLATFORM_LED_PIN, on);
}

bool platform_button_read(void)
{
    // кнопка замыкает вывод на землю: нажата, когда на выводе ноль
    return gpio_get(PLATFORM_BUTTON_PIN) == 0;
}
