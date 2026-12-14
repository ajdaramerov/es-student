#include "led-task.h"
#include "pico/stdlib.h"

static const uint LED_PIN = 25;

static led_state_t led_state = LED_STATE_BLINK;
static uint32_t led_period_ms = 1000;
static bool led_is_on = false;
static uint64_t last_toggle_us = 0;


// Устанавливаем физическое состояние светодиода
static void led_set(bool on)
{
    led_is_on = on;
    gpio_put(LED_PIN, led_is_on);
}


// Проверяем, прошёл ли заданный интервал времени
static bool period_elapsed(uint64_t *last_us, uint64_t period_us)
{
    uint64_t now_us = time_us_64();

    if (now_us - *last_us >= period_us)
    {
        *last_us += period_us;

        // Если сильно отстали от расписания,
        // начинаем отсчёт заново
        if (now_us - *last_us >= period_us)
        {
            *last_us = now_us;
        }

        return true;
    }

    return false;
}


// Инициализация задачи светодиода
void led_task_init(void)
{
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    led_period_ms = 1000;
    led_set(false);

    led_task_set_state(LED_STATE_BLINK);
}


// Устанавливаем режим работы светодиода
void led_task_set_state(led_state_t state)
{
    led_state = state;

    switch (led_state)
    {
        case LED_STATE_OFF:
            led_set(false);
            break;

        case LED_STATE_ON:
            led_set(true);
            break;

        case LED_STATE_BLINK:
            led_set(!led_is_on);
            last_toggle_us = time_us_64();
            break;
    }
}


// Обработчик задачи светодиода
void led_task_handle(void)
{
    switch (led_state)
    {
        case LED_STATE_OFF:
            break;

        case LED_STATE_ON:
            break;

        case LED_STATE_BLINK:
            if (period_elapsed(&last_toggle_us,
                               (uint64_t)led_period_ms * 500))
            {
                led_set(!led_is_on);
            }
            break;
    }
}


// Возвращаем текущий режим
led_state_t led_task_get_state(void)
{
    return led_state;
}


// Устанавливаем период мигания
bool led_task_set_period_ms(uint32_t period_ms)
{
    if (period_ms == 0)
    {
        return false;
    }

    led_period_ms = period_ms;

    return true;
}


// Возвращаем текущий период мигания
uint32_t led_task_get_period_ms(void)
{
    return led_period_ms;
}