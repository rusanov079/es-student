#include "api/api.h"

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "api/api-commands.h"
#include "button-task/button-task.h"
#include "device/device.h"
#include "firmware.h"
#include "led-task/led-task.h"
#include "pi-task/pi-task.h"
#include "platform/platform.h"
#include "profiling/profiling.h"
#include "systime/systime.h"

#define PI_TERMS_DEFAULT 1000000

// Число без знака из десятичной записи; false, если в записи не только цифры
// или число не помещается в uint32_t
static bool parse_u32(const char *text, uint32_t *value)
{
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0]))
    {
        return false;
    }

    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}

// общий ответ всех четырёх команд: состояние и период
static void print_led_state(void)
{
    const char *name = "off";

    if (led_task_get_state() == LED_STATE_ON)
    {
        name = "on";
    }
    else if (led_task_get_state() == LED_STATE_BLINK)
    {
        name = "blink";
    }

    printf("led: %s, period %u ms\n", name, (unsigned)led_task_get_period_ms());
}

static void cmd_info(const command_t *command)
{
    device_info_t info;
    device_get_info(&info);

    printf("name: %s\n", FIRMWARE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", FIRMWARE_PROJECT);
    printf("repo: %s\n", FIRMWARE_REPO);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.serial);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",
           (unsigned)info.chip_manufacturer, (unsigned)info.chip_part, (unsigned)info.chip_revision);
    printf("pico-sdk: %s\n", info.pico_sdk);
}

static void cmd_uptime(const command_t *command)
{
    printf("uptime: %llu ms\n", (unsigned long long)systime_ms());
}

static void cmd_profiling(const command_t *command)
{
#if PROFILING_ENABLED
    for (uint32_t id = 0; id < PROFILING_STOPWATCH_COUNT; id++)
    {
        profiling_result_t result;

        if (!profiling_get(id, &result))
        {
            continue;
        }

        printf("%-10s count %-10u mean %u.%02u us  max %u us\n",
               result.name,
               (unsigned)result.count,
               (unsigned)result.mean_us,
               (unsigned)result.mean_frac,
               (unsigned)result.max_us);
    }
#else
    printf("profiling is disabled in this build\n");
#endif
}

static void cmd_profiling_reset(const command_t *command)
{
    profiling_reset();
    printf("profiling reset\n");
}

static void cmd_led_enable(const command_t *command)
{
    led_task_set_state(LED_STATE_ON);
    print_led_state();
}

static void cmd_led_disable(const command_t *command)
{
    led_task_set_state(LED_STATE_OFF);
    print_led_state();
}

static void cmd_led_blink(const command_t *command)
{
    led_task_set_state(LED_STATE_BLINK);
    print_led_state();
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period_ms;

    if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms))
    {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    // годится ли такой период, решает задача светодиода
    if (!led_task_set_period_ms(period_ms))
    {
        printf("error: period_ms must be greater than 0\n");
        return;
    }

    print_led_state();
}

static void cmd_button(const command_t *command)
{
    printf("button 1: %s, presses %u\n",
           button_task_is_pressed(PLATFORM_BUTTON_LED) ? "pressed" : "released",
           (unsigned)button_task_get_press_count(PLATFORM_BUTTON_LED));
    printf("button 2: %s, presses %u\n",
           button_task_is_pressed(PLATFORM_BUTTON_PERIOD) ? "pressed" : "released",
           (unsigned)button_task_get_press_count(PLATFORM_BUTTON_PERIOD));
}

static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = PI_TERMS_DEFAULT;

    if (command->argc > 1 || (command->argc == 1 && !parse_u32(command->argv[0], &terms)))
    {
        printf("error: usage pi_start [<terms>]\n");
        return;
    }

    if (terms == 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }

    if (!pi_task_start(terms))
    {
        printf("error: pi is busy\n");
        return;
    }

    printf("pi: started, %u terms\n", (unsigned)terms);
}

static void cmd_pi(const command_t *command)
{
    double value;
    uint32_t time_ms;

    if (pi_task_get_result(&value, &time_ms))
    {
        printf("pi: %.9f in %u ms\n", value, (unsigned)time_ms);
        return;
    }

    if (pi_task_is_running())
    {
        printf("pi: running\n");
        return;
    }

    printf("pi: not started\n");
}

// Таблица команд: имя, справка для help и обработчик
const api_command_t api_commands[] =
{
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"led_enable", "turn led on", cmd_led_enable},
    {"led_disable", "turn led off", cmd_led_disable},
    {"led_blink", "make led blink", cmd_led_blink},
    {"led_period", "set blink period: led_period <period_ms>", cmd_led_period},
    {"button", "button state and press count", cmd_button},
    {"pi_start", "start pi calculation: pi_start [terms]", cmd_pi_start},
    {"pi", "pi result or state", cmd_pi},
    {"profiling", "profiling stopwatch results", cmd_profiling},
    {"profiling_reset", "reset profiling results", cmd_profiling_reset},
};

const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);
