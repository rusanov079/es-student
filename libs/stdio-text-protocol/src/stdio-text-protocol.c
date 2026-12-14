#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>

#include "pico/stdlib.h"

// состояние протокола: всё своё, закрытое словом static
static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint line_length = 0;
static command_t command;
static bool line_truncated = false;


void stdio_text_protocol_init(void)
{
    line_length = 0;
    line_truncated = false;
}


const command_t *stdio_text_protocol_handle(void)
{
    int symbol = getchar_timeout_us(0);

    // Символа нет - и команды нет
    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    // Конец строки
    if (symbol == '\r' || symbol == '\n')
    {
        // Пустую строку пропускаем
        if (line_length == 0)
        {
            return NULL;
        }

        putchar('\n');

        line[line_length] = '\0';

        // переносим пометку о длинной строке в команду и гасим ее
        // для следующей строки
        command.truncated = line_truncated;
        line_truncated = false;

        // делим строку на слова на месте одним проходом
        command.name = NULL;
        command.argc = 0;

        for (uint i = 0; i < line_length; i++)
        {
            // пробел становится нулевым символом - границей между словами
            if (line[i] == ' ')
            {
                line[i] = '\0';
                continue;
            }

            // слово начинается в начале строки или сразу после нуля
            if (i == 0 || line[i - 1] == '\0')
            {
                if (command.name == NULL)
                {
                    command.name = &line[i];
                }
                else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
                {
                    command.argv[command.argc] = &line[i];
                    command.argc++;
                }
                else
                {
                    // слово сверх четырех аргументов: команда принята не целиком
                    command.truncated = true;
                }
            }
        }

        line_length = 0;

        // строка из одних пробелов не дала ни одного слова
        if (command.name == NULL)
        {
            return NULL;
        }

        return &command;
    }

    // Backspace: убрать последний символ из буфера и стереть его на экране
    if (symbol == 0x08 || symbol == 0x7f)
    {
        if (line_length > 0)
        {
            line_length--;
            // на экране снова видно то, что лежит в буфере
            line_truncated = false;
            putchar('\b');
            putchar(' ');
            putchar('\b');
        }
        return NULL;
    }

    // обычный символ: кладем в буфер и повторяем в терминал
    if (line_length + 1 < STDIO_TEXT_PROTOCOL_LINE_SIZE)
    {
        line[line_length] = (char)symbol;
        line_length++;
        putchar(symbol);
    }
    else
    {
        // буфер полон: символ не сохраняем, строку помечаем переполненной
        line_truncated = true;
    }

    return NULL;
}
