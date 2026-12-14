#include "api.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <string.h>
#include "led-task.h"
#include "pico/stdlib.h"
#include "device.h"
#include "profiling.h"


// Число членов ряда по умолчанию
#define CALC_PI_DEFAULT_TERMS 1000000


// Тип указателя на функцию-обработчик команды
typedef void (*api_callback_t)(const command_t *command);


// Запись в таблице команд
typedef struct
{
    const char *name;
    const char *help;
    api_callback_t callback;
} api_command_t;

// Проверяет и преобразует строку в uint32_t
static bool parse_u32(const char *text, uint32_t *value)
{
    if (text == NULL || value == NULL || *text == '\0')
    {
        return false;
    }

    // Разрешаем только десятичные цифры.
    // Это также отклоняет отрицательные числа и знаки.
    for (const char *p = text; *p != '\0'; p++)
    {
        if (*p < '0' || *p > '9')
        {
            return false;
        }
    }

    char *end = NULL;

    errno = 0;
    unsigned long number = strtoul(text, &end, 10);

    if (errno == ERANGE || end == text || *end != '\0')
    {
        return false;
    }

    if (number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;

    return true;
}


// Вычисление числа PI по ряду Лейбница
static double calc_pi(uint32_t terms)
{
    double sum = 0.0;
    double sign = 1.0;

    for (uint32_t k = 0; k < terms; k++)
    {
        sum += sign / (2.0 * k + 1.0);
        sign = -sign;
    }

    return 4.0 * sum;
}

static void cmd_info(const command_t *command)
{
    (void)command;

    device_info();
}


static void cmd_uptime(const command_t *command)
{
    (void)command;

    uint64_t uptime_ms = time_us_64() / 1000;

    printf("uptime: %llu ms\n", (unsigned long long)uptime_ms);
}


static void cmd_calc_pi(const command_t *command)
{
    uint32_t terms = CALC_PI_DEFAULT_TERMS;

    // Допускается не более одного аргумента
    if (command->argc > 1)
    {
        printf("error: usage calc_pi [terms]\n");
        return;
    }

    // Если аргумент передан, разбираем его
    if (command->argc == 1)
    {
        if (!parse_u32(command->argv[0], &terms))
        {
            printf("error: usage calc_pi [terms]\n");
            return;
        }
    }

    // Нулевое количество членов ряда недопустимо
    if (terms == 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }

    uint64_t start_us = time_us_64();

    double pi_result = calc_pi(terms);

    uint64_t spent_us = time_us_64() - start_us;

    printf("pi: %.9f\n", pi_result);
    printf("time: %llu ms\n", (unsigned long long)(spent_us / 1000));
}


static void cmd_main_time_exec(const command_t *command)
{
    (void)command;

    printf(
        "iteration avg %.2f us, max %u us\n",
        profiling_avg_us(),
        (unsigned)profiling_max_us()
    );
}


static void cmd_main_time_reset(const command_t *command)
{
    (void)command;

    profiling_reset_max();

    printf("max reset\n");
}

static const api_command_t commands[] =
{
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},

    {"led_enable", "turn LED on", cmd_led_enable},
    {"led_disable", "turn LED off", cmd_led_disable},
    {"led_blink", "blink LED", cmd_led_blink},
    {"led_period", "set LED period in ms", cmd_led_period},

    {"calc_pi", "calculate pi: calc_pi [terms]", cmd_calc_pi},
    {"main_time_exec", "superloop iteration: average and maximum", cmd_main_time_exec},
    {"main_time_reset", "reset maximum iteration", cmd_main_time_reset}
};

static void print_led_status(void)
{
    const char *state_name;

    switch (led_task_get_state())
    {
        case LED_STATE_OFF:
            state_name = "off";
            break;

        case LED_STATE_ON:
            state_name = "on";
            break;

        case LED_STATE_BLINK:
            state_name = "blink";
            break;

        default:
            state_name = "unknown";
            break;
    }

    printf("led: %s, period %u ms\n",
           state_name,
           (unsigned)led_task_get_period_ms());
}

static void cmd_led_enable(const command_t *command)
{
    (void)command;

    led_task_set_state(LED_STATE_ON);
    print_led_status();
}

static void cmd_led_disable(const command_t *command)
{
    (void)command;

    led_task_set_state(LED_STATE_OFF);
    print_led_status();
}

static void cmd_led_blink(const command_t *command)
{
    (void)command;

    led_task_set_state(LED_STATE_BLINK);
    print_led_status();
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period_ms;

    if (command->argc != 1 ||
        !parse_u32(command->argv[0], &period_ms))
    {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    if (!led_task_set_period_ms(period_ms))
    {
        printf("error: period_ms must be greater than 0\n");
        return;
    }

    print_led_status();
}

static const uint32_t command_count =
    sizeof(commands) / sizeof(commands[0]);


// --------------------------------------------------
// Основная функция API
// --------------------------------------------------

void api_handle(const command_t *command)
{
    if (command == NULL || command->name == NULL)
    {
        return;
    }

    // 1. Проверяем, полностью ли принята команда
    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    }

    // 2. Команда help обрабатывается отдельно
    if (strcmp(command->name, "help") == 0)
    {
        printf("%-16s %s\n", "help", "list of commands");

        for (uint32_t i = 0; i < command_count; i++)
        {
            printf(
                "%-16s %s\n",
                commands[i].name,
                commands[i].help
            );
        }

        return;
    }

    // 3. Ищем команду в таблице
    for (uint32_t i = 0; i < command_count; i++)
    {
        if (strcmp(command->name, commands[i].name) == 0)
        {
            commands[i].callback(command);
            return;
        }
    }

    // 4. Если команда не найдена
    printf(
        "error: unknown command '%s', try help\n",
        command->name
    );
}