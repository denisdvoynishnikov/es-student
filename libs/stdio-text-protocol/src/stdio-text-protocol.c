#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>
#include "pico/stdlib.h"

static command_t command;

static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint line_length = 0;
static uint argc = 0;
static bool name_pointed = false;

void stdio_text_protocol_init(void)
{
    line_length = 0;
    argc = 0;
    name_pointed = false;
}

const command_t *stdio_text_protocol_handle(void)
{   
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    if (symbol == '\r' || symbol == '\n')
    {
        putchar(0x0A);

        if (line_length == 0)
        {
            return NULL;
        }
        
        if (line_length <= STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
        {
            line[line_length++] = '\0';
        }
        else
        {
            line[STDIO_TEXT_PROTOCOL_LINE_SIZE - 1] = '\0';
        }
        
        uint efficient_length = (line_length > STDIO_TEXT_PROTOCOL_LINE_SIZE) ? STDIO_TEXT_PROTOCOL_LINE_SIZE : line_length;
        
        command.name = NULL;
        command.argc = 0;
        command.truncated = false;

        name_pointed = false;
        argc = 0;

        for (int i = 0; i < efficient_length; i++)
        {
            if ((i == 0 && line[i] != '\0') || (line[i-1] == '\0' && line[i] != '\0'))
            {
                if (!name_pointed)
                {
                    command.name = &line[i];
                    name_pointed = true;
                }
                else
                {
                    if (argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
                    {
                        command.argv[argc] = &line[i];
                    }
                    argc++;
                }
            }
        }

        command.argc = argc;

        if (line_length > STDIO_TEXT_PROTOCOL_LINE_SIZE || argc > STDIO_TEXT_PROTOCOL_MAX_ARGS)
        {
            command.truncated = true;
        }

        line_length = 0;
        
        return &command;
    }

    if (symbol == 0x08 || symbol == 0xFE)
    {
        if (line_length > 0)
        {
            line_length--;
            putchar(0x08);
            putchar(0x20);
            putchar(0x08);
        }
        return NULL;
    }

    if (symbol >= 0x20 && symbol <= 0x7E)
    {
        putchar(symbol);

        if (line_length < STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
        {
            line[line_length++] = (symbol == ' ') ? '\0' : (char)symbol;
        }
        
        return NULL;
    }
    
    return NULL;
}
