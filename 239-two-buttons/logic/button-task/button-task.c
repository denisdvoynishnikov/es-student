#include "button-task/button-task.h"

#include "platform/platform.h"
#include "systime/systime.h"
#include "logging/log.h"

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    RELEASED,
    PRESSING,
    PRESSED,
    RELEASING,
    PRESSED2,
    RELEASING2,
} button_debounce_state_t;

#define BUTTON_DEBOUNCE_MS 20
#define BUTTON_LONG_PRESS_MS 1000

typedef struct {
    //const char *name;
    uint32_t press_count;
    uint32_t press_tic_ms;
    button_debounce_state_t state;
    button_task_callback_t on_press;
    button_task_callback_t on_long_press;
} button_state_t;

static button_state_t button_state[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t button, button_task_callback_t on_press, button_task_callback_t on_long_press)
{
    button_state[button].on_press = on_press;
    button_state[button].on_long_press = on_long_press;
    button_state[button].press_count = 0;
    button_state[button].state = RELEASED;
}

void button_ctrl(platform_button_t button)
{
    uint32_t now_ms = systime_ms();
    button_state_t *bs = &button_state[button];

    bool button_pressed = platform_button_read(button);
    
    switch (bs->state)
    {
        case RELEASED:
            if (button_pressed) {
                bs->press_tic_ms = now_ms;
                bs->state = PRESSING;
                LOG_DBG("goto PRESSING\n");
            }
            break;
        case PRESSING:
            if (!button_pressed) {
                bs->state = RELEASED;
                LOG_DBG("goto RELEASED\n");
            } else if (now_ms - bs->press_tic_ms > BUTTON_DEBOUNCE_MS) {
                bs->state = PRESSED;
                LOG_DBG("goto PRESSED\n");
            }
            break;
        case PRESSED:
            if (!button_pressed) {
                bs->press_tic_ms = now_ms;
                bs->state = RELEASING;
                LOG_DBG("goto RELEASING\n");
            } else if (now_ms - bs->press_tic_ms >= BUTTON_LONG_PRESS_MS) {
                bs->state = PRESSED2;
                LOG_DBG("goto PRESSED2\n");
                if (bs->on_long_press != NULL) {
                    bs->on_long_press();
                    LOG_DBG("call ON_LONG_PRESS\n");
                }         
            }
            break;
        case RELEASING:
            if (button_pressed) {
                bs->state = PRESSED;
                LOG_DBG("goto PRESSED\n");
            } else if (now_ms - bs->press_tic_ms > BUTTON_DEBOUNCE_MS) {
                bs->state = RELEASED;
                LOG_DBG("goto RELEASED\n");
                if (bs->on_press != NULL) {
                    bs->on_press();
                    LOG_DBG("call ON_PRESS\n");
                }
            }
            break;
        case PRESSED2:
            if (!button_pressed) {
                bs->press_tic_ms = now_ms;
                bs->state = RELEASING2;
                LOG_DBG("goto RELEASING2\n");
            }
            break;
        case RELEASING2:
            if (button_pressed) {
                bs->state = PRESSED2;
                LOG_DBG("goto PRESSED2\n");
            } else if (now_ms - bs->press_tic_ms > BUTTON_DEBOUNCE_MS) {
                bs->state = RELEASED;
                LOG_DBG("goto RELEASED\n");
            }
    }
}

void button_task_handle(void)
{
    for(int i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        button_ctrl(i);
    }
}

bool button_task_is_pressed(platform_button_t button)
{
    return button_state[button].state;
} 

uint32_t button_task_get_press_count(platform_button_t button)
{
    return button_state[button].press_count;
}