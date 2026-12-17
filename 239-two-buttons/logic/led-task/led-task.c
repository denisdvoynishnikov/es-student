#include "led-task/led-task.h"

#include <stdint.h>
#include <stdbool.h>

#include "systime/systime.h"
#include "platform/platform.h"
// Состояние задачи: внутреннее связывание, только для этого файла
#define LED_HALF_PERIOD_US 500000

static led_state_t led_state;
static uint64_t half_period_us;
static uint64_t last_toggle_us;
static bool led_set;

static uint32_t period_ms;

//static const uint32_t half_period_store[] = {125000, 250000, 500000};
//static const uint32_t half_period_store_len = sizeof(half_period_store) / sizeof(half_period_store[0]);
//static uint32_t half_period_index;

bool led_task_set_period_ms(uint32_t new_period_ms)
{
    // С нулевым полупериодом светодиод переключался бы
    // на каждой итерации: такой период не принимается
    if (new_period_ms == 0) {
        return false;
    }
    period_ms = new_period_ms;
    half_period_us = (uint64_t)period_ms * 1000 / 2;
    return true;
}

void led_task_init(void)
{
    half_period_us = LED_HALF_PERIOD_US;
    led_state = LED_STATE_BLINK;
    //half_period_index = 0;
}

void led_task_set_state(led_state_t state)
{
    led_state = state;

    // Действие при входе: выполняется один раз, в момент перехода
    switch (led_state) {
    case LED_STATE_OFF:
        led_set = false;
        platform_led_set(led_set);
        break;
    case LED_STATE_ON:
        led_set = true;
        platform_led_set(led_set);
        break;
    case LED_STATE_BLINK:
        // Первое переключение — на ближайшей итерации
        last_toggle_us = 0;
        break;
    }
}

void led_task_next_state(void)
{
    switch (led_state)
    {
        case LED_STATE_OFF:
            led_task_set_state(LED_STATE_ON);
            break;
        case LED_STATE_ON:
            led_task_set_state(LED_STATE_OFF);
            break;
        case LED_STATE_BLINK:
            led_task_set_state(LED_STATE_ON);
            //led_task_set_state(LED_STATE_OFF);
            break;
    }
}

void led_task_blink_state(void){
    led_task_set_state(LED_STATE_BLINK);
}

void led_task_next_period(void)
{
    // half_period_us = half_period_store[++half_period_index % half_period_store_len]; // с этим кодом проверка не работает !"№;%:?"
    static const uint32_t periods_ms[] = { 250, 500, 1000 };
    const uint32_t count = sizeof(periods_ms) / sizeof(periods_ms[0]);

    // следующий за текущим; если текущего нет в круге — первый
    uint32_t next = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        if (periods_ms[i] == period_ms)
        {
            next = (i + 1) % count;
            break;
        }
    }

    led_task_set_period_ms(periods_ms[next]);

}

void led_task_handle(void)
{
    switch (led_state) {
    case LED_STATE_OFF:
    case LED_STATE_ON:
        // Светодиод установлен при входе в состояние, делать нечего
        break;
    case LED_STATE_BLINK:
        if (systime_period_elapsed(&last_toggle_us, half_period_us)) {
            led_set = !led_set;
            platform_led_set(led_set);
        }
        break;
    }
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

uint32_t led_task_get_period_ms(void)
{
    return (uint32_t)(half_period_us * 2 / 1000);
}