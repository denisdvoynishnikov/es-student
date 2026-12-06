#include "button-task.h"
#include "led-task.h"

#include "pico/stdlib.h"
#include "hardware/gpio.h"

typedef enum {
    BUTTON_RELEASED,
    BUTTON_RISING,
    BUTTON_PRESSED,
    BUTTON_FALLING,
} button_debounce_state_t;

#define BUTTON_PIN  15
#define BUTTON_DEBOUNCE_US 20000

static button_debounce_state_t button_debounce_state;
static uint64_t button_debounce_tic_us;
static uint32_t button_press_counter;
static bool button_pin_state;

static void button_pin_init()
{
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);
}

void button_task_init(void)
{
    button_pin_init();
    button_debounce_state = BUTTON_RELEASED;
    button_press_counter = 0;
}

void button_task_handle(void)
{
    // читаем уровень: нажатая кнопка замыкает вывод на землю и даёт ноль
    bool button_pin_state_changed = (button_pin_state != !gpio_get(BUTTON_PIN));
    button_pin_state = (button_pin_state != button_pin_state_changed);

    // читаем часы
    uint64_t now_us = time_us_64();

    switch (button_debounce_state)
    {
    // переходы по таблице; при переходе в «нажата»
    // увеличиваем счётчик и вызываем led_task_next_state()
    case BUTTON_RELEASED:
    case BUTTON_PRESSED:
        if (button_pin_state_changed) {
            button_debounce_tic_us = now_us;
            button_debounce_state = button_pin_state ? BUTTON_RISING : BUTTON_FALLING;
        }
        break;
    case BUTTON_RISING:
    case BUTTON_FALLING:
        if (!button_pin_state_changed)
        {
            if (now_us - button_debounce_tic_us > BUTTON_DEBOUNCE_US)
            {
                if (button_pin_state)
                {
                    button_debounce_state = BUTTON_PRESSED;
                    button_press_counter++;
                    led_task_next_state();
                }
                else
                {
                    button_debounce_state = BUTTON_RELEASED;
                }
            }
        }
        else
        {
            if (button_pin_state)
            {
                button_debounce_state = BUTTON_PRESSED;
            }
            else
            {
                button_debounce_state = BUTTON_RELEASED;
            }
        }
        break;
    }
}

bool button_task_is_pressed(void)
{
    return button_pin_state;
} 

uint32_t button_task_get_press_count(void)
{
    return button_press_counter;
}