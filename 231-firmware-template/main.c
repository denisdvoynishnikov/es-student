#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "api.h"
#include "stdio-text-protocol.h"

#include "led.h"
#include "profiling.h"

int main()
{
    stdio_init_all();
    stdio_text_protocol_init();

    led_init();

    profiling_init();
  
    while (1)
    {
        const command_t *command = stdio_text_protocol_handle();
        if (command != NULL)
        {
            api_handle(command);
        }
    }
}
