
#include "stdio-text-protocol.h"

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "pico/error.h"

// Переменные протокола доступны только внутри этого файла
static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t line_length = 0;
static uint32_t overflow_count = 0;
static command_t command;


// Инициализация протокола
void stdio_text_protocol_init(void)
{
    line_length = 0;
    overflow_count = 0;
    line[0] = '\0';

    command.name = NULL;
    command.argc = 0;
    command.truncated = false;
}


// Чтение и обработка одного символа
const command_t *stdio_text_protocol_handle(void)
{
    // Читаем один символ, не ожидая его
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    // Обработка конца строки
    if (symbol == '\r' || symbol == '\n')
    {
        if (line_length == 0 && overflow_count == 0)
        {
            return NULL;
        }

        putchar('\n');

        line[line_length] = '\0';

        command.name = NULL;
        command.argc = 0;
        command.truncated = (overflow_count > 0);

        // Разделяем строку на слова
        char *p = line;

        while (*p != '\0')
        {
            // Пропускаем пробелы
            while (*p == ' ')
            {
                *p = '\0';
                p++;
            }

            if (*p == '\0')
            {
                break;
            }

            // Первое слово — имя команды
            if (command.name == NULL)
            {
                command.name = p;
            }
            // Остальные слова — аргументы
            else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
            {
                command.argv[command.argc++] = p;
            }
            else
            {
                command.truncated = true;
            }

            // Переходим к следующему слову
            while (*p != '\0' && *p != ' ')
            {
                p++;
            }
        }

        // Сбрасываем состояние для следующей строки
        line_length = 0;
        overflow_count = 0;

        // Если строка состояла только из пробелов
        if (command.name == NULL)
        {
            return NULL;
        }

        return &command;
    }

    // Обработка Backspace
    if (symbol == 0x08 || symbol == 0x7f)
    {
        if (overflow_count > 0)
        {
            overflow_count--;
        }
        else if (line_length > 0)
        {
            line_length--;
            line[line_length] = '\0';
        }
        else
        {
            return NULL;
        }

        // Стираем символ в терминале
        putchar('\b');
        putchar(' ');
        putchar('\b');

        return NULL;
    }

    // Обработка печатных символов
    if (symbol >= 32 && symbol <= 126)
    {
        // Если есть место, сохраняем символ
        if (line_length < STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
        {
            line[line_length] = (char)symbol;
            line_length++;
            line[line_length] = '\0';
        }
        else
        {
            // Буфер переполнен
            if (overflow_count < UINT32_MAX)
            {
                overflow_count++;
            }
        }

        // Повторяем символ в терминале
        putchar(symbol);
    }

    return NULL;
}
