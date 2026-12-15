#include "button-task/button-task.h"

#include "platform/platform.h"
#include "systime/systime.h"

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    BUTTON_RELEASED,
    BUTTON_RISING,
    BUTTON_PRESSED,
    BUTTON_FALLING,
} button_debounce_state_t;

static button_debounce_state_t button_debounce_state;

#define BUTTON_DEBOUNCE_US 20000

static uint64_t button_debounce_tic_us;
static uint32_t button_press_counter;
static bool button_pin_state;
static bool button_pin_stable;

static button_task_callback_t button_callback;

void button_task_init(button_task_callback_t on_press)
{
    button_callback = on_press;
	button_debounce_state = BUTTON_RELEASED;
    button_press_counter = 0;
    button_pin_stable = true;
}

void button_task_handle(void)
{
    // читаем уровень: нажатая кнопка замыкает вывод на землю и даёт ноль
    bool button_pin_state_changed = (button_pin_state != !platform_button_read());
    button_pin_state = (button_pin_state != button_pin_state_changed);

    // читаем часы
    uint64_t now_us = systime_us();

    if (button_pin_stable)
    {
        if (button_pin_state_changed) {
            button_debounce_tic_us = now_us;
            button_pin_stable = false;
        }
    }
    else
    {
        if (now_us - button_debounce_tic_us > BUTTON_DEBOUNCE_US)
        {
            if (button_pin_state)
            {
                button_press_counter++;
                if (button_callback != NULL) 
                {
                    button_callback();
                }    
            }
            button_pin_stable = true;              
        }
        
        if (button_pin_state_changed)
        {
            button_pin_stable = true;  
        }
    }
    
    switch (button_debounce_state)
    {
        case BUTTON_RELEASED:
        case BUTTON_PRESSED:
        case BUTTON_RISING:
        case BUTTON_FALLING:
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