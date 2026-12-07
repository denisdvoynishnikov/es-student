#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "api.h"
#include "stdio-text-protocol.h"

#include "led-task.h"
#include "button-task.h"
#include "pi-task.h"
#include "profiling.h"

int main()
{
    stdio_init_all();
    stdio_text_protocol_init();

    led_task_init();
    button_task_init();
    pi_task_init();

    profiling_init();
  
    while (1)
    {
        const command_t *command = stdio_text_protocol_handle();
        if (command != NULL)
        {
            api_handle(command);
        }
        led_task_handle();
        button_task_handle();
        pi_task_handle();
    }
}
