#include "button-task/button-task.h"

#include "platform/platform.h"
#include "systime/systime.h"
#include "logging/log.h"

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

#define BUTTON_DEBOUNCE_MS 20

//static uint64_t button_debounce_tic_us;
//static uint32_t button_press_counter;
//static bool button_pin_state;
//static bool button_pin_stable;

//static button_task_callback_t button_callback;

typedef struct {
    //const char *name;
    uint32_t press_count;
    uint32_t press_tic_ms;
    bool state_stable;
    bool state;
    button_task_callback_t press_call;
    button_task_callback_t long_call;
} button_ctrl_t;

static button_ctrl_t button_ctrl[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t button, button_task_callback_t on_press)
{
    button_ctrl[button].press_call = on_press;
    button_ctrl[button].press_count = 0;
    button_ctrl[button].state_stable = true;

    button_debounce_state = BUTTON_RELEASED; 
}

void button_ctrl_handle(int id)
{
    uint32_t now_ms = systime_ms();
    button_ctrl_t *bc = &button_ctrl[id];

    // читаем уровень: нажатая кнопка замыкает вывод на землю и даёт ноль
    bool button_pin_state_changed = (bc->state != !platform_button_read(id));
    bc->state = (bc->state != button_pin_state_changed);

    if (bc->state_stable)
    {
        if (button_pin_state_changed) {
            bc->press_tic_ms = now_ms;
            bc->state_stable = false;
        }
    }
    else
    {
        if (now_ms - bc->press_tic_ms > BUTTON_DEBOUNCE_MS)
        {
            if (bc->state)
            {
                bc->press_count++;
                if (bc->press_call != NULL) 
                {
                    (bc->press_call)();
                }    
            }
            bc->state_stable = true;              
        }
        
        if (button_pin_state_changed)
        {
            bc->state_stable = true;  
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

void button_task_handle(void)
{
    for(int i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        button_ctrl_handle(i);
    }
}

bool button_task_is_pressed(platform_button_t button)
{
    return button_ctrl[button].state;
} 

uint32_t button_task_get_press_count(platform_button_t button)
{
    return button_ctrl[button].press_count;
}