#include "api/api.h"

#include <stdio.h>
#include <string.h>

#include "api/api-commands.h"

void api_handle(const command_t *command)
{
    // Команда принята не целиком, не выполняем
    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    }

    // help обрабатывает сам api: строка о себе и вся таблица
    if (strcmp(command->name, "help") == 0)
    {
        printf("%-17s %s\n", "help", "list of commands");
        for (uint32_t i = 0; i < api_command_count; i++)
        {
            printf("%-17s %s\n", api_commands[i].name, api_commands[i].help);
        }
        return;
    }

    // Имя есть в таблице, вызвать обработчик
    for (uint32_t i = 0; i < api_command_count; i++)
    {
        if (strcmp(command->name, api_commands[i].name) == 0)
        {
            api_commands[i].callback(command);
            return;
        }
    }

    // Имени нет, отказ с подсказкой
    printf("error: unknown command '%s', try help\n", command->name);
}
