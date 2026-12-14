#include "api.h"

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "pico/stdlib.h"

#include "firmware.h"

#include "device/device.h"
#include "led-task.h"
#include "button-task.h"
#include "pi-task.h"
#include "profiling/profiling.h"

#include "logging/log.h"

// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.

static bool parse_u32(const char *text, uint32_t *value)
{
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0]))
    {
        return false;
    }

    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}

static void cmd_info(const command_t *command)
{
    device_info_t info;
    device_get_info(&info);
    
    printf("name: %s\n", FIRMWARE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", FIRMWARE_PROJECT);
    printf("repo: %s\n", FIRMWARE_REPO);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.board_id);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n", (unsigned)info.manufacturer, (unsigned)info.part, (unsigned)info.revision);
    printf("pico-sdk: %s\n", info.sdk_version);
}

static void cmd_uptime(const command_t *command)
{
    printf("uptime: %llu ms\n", systime_period_elapsed() / 1000);
}

static void print_led_state(void)
{
    //массив констант текста из enum
    static const char *const names[] = {"off", "on", "blink"};
    //форматка печати led: <состояние>, period <период> ms, состояние — off | on | blink
    printf("led: %s, period: %lu ms\n", names[led_task_get_state()], (unsigned long)led_task_get_period_ms());
    return;
}

static void cmd_led_enable(const command_t *command)
{
    // вызвать функцию менющую состояние светодиода
    led_task_set_state(LED_STATE_ON);
    // ответ: состояние и период светодиода
    print_led_state();
}

static void cmd_led_disable(const command_t *command)
{
    // вызвать функцию менющую состояние светодиода
    led_task_set_state(LED_STATE_OFF);
    // ответ: состояние и период светодиода
    print_led_state();
}

static void cmd_led_blink(const command_t *command)
{
    // вызвать функцию менющую состояние светодиода
    led_task_set_state(LED_STATE_BLINK);
    // ответ: состояние и период светодиода
    print_led_state();
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period_ms;

    if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms))
    {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    // годится ли такой период, решает задача светодиода
    if (!led_task_set_period_ms(period_ms))
    {
        printf("error: period_ms must be greater than 0\n");
        return;
    }

    // ответ: состояние и период светодиода
    print_led_state();
}

static void cmd_button(const command_t *command)
{
    static const char *const states[] = {"released", "pressed"};
    printf("button: %s, presses: %u\n", button_task_is_pressed() ? states[1] : states[0], (unsigned)button_task_get_press_count());
    return;
}

static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = PI_DEFAULT_TERMS;

    if (command->argc > 1)
    {
        printf("error: usage pi_start [<terms>]\n");
        return;
    }

    if (command->argc == 1 && !parse_u32(command->argv[0], &terms))
    {
        printf("error: usage pi_start [<terms>]\n");
        return;
    }

    if (terms == 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }

    if (!pi_task_start(terms))
    {
        printf("error: pi is busy\n");
        return;
    }
    printf("pi: started, %lu terms\n", (unsigned long)terms);
}

static void cmd_pi(const command_t *command)
{
    pi_calc_state_t pi_calc_state = pi_task_get_state();
    double pi_result = 0;
    uint32_t pi_spent_ms = 0;
    
    switch (pi_calc_state)
    {
        case PI_CALC_IDLE:
            printf("pi: not started\n");
            break;

        case PI_CALC_RUNNING:
            printf("pi: running\n");
            break;
            
        case PI_CALC_READY:
            if (pi_task_get_result(&pi_result, &pi_spent_ms))
            {
                printf("pi: %.9f in %lu ms\n", pi_result, (unsigned long)pi_spent_ms);
            }
            else
            {
                printf("error: unknown\n");
            }
    }
}

static void cmd_profiling(const command_t *command)
{
#if PROFILING_ENABLED
    profiling_result_t res;

    for (int id = 0; id < PROFILING_STOPWATCH_NUMBER; id++)
    {
        if (profiling_get(id, &res))
        {
            printf("%-10s count %-10lu mean %.2f us  max %lu us\n", res.name, (unsigned long)res.cycles, res.avg_us, (unsigned long)res.max_us);
        }
    }
#else
    printf("profiling is disabled in this build\n");
#endif
}

static void cmd_profiling_reset(const command_t *command)
{
    profiling_reset();
}

// обработчик команды: получает имя и аргументы
typedef void (*api_callback_t)(const command_t *command);

// команда прибора: имя, справка для help и обработчик
typedef struct
{
    const char *name;
    const char *help;
    api_callback_t callback;
} api_command_t;

const api_command_t api_commands[] = {
    { "info", "device passport", cmd_info },
    { "uptime", "time since reset", cmd_uptime },
    //{ "calc_pi", "calculate pi: calc_pi [terms]", cmd_calc_pi },
    //{ "main_time_exec", "superloop iteration: average and maximum", cmd_main_time_exec },
    //{ "main_time_reset", "reset maximum iteration", cmd_main_time_reset },

    { "led_enable", "turn led on", cmd_led_enable },
    { "led_disable", "turn led off", cmd_led_disable },
    { "led_blink", "blink led", cmd_led_blink },
    { "led_period", "set blink period: led_period <period_ms>", cmd_led_period },

    { "button", "button state and presses", cmd_button },

    { "pi_start", "start pi calculation: pi_start [<terms>]", cmd_pi_start },
    { "pi", "pi result or calculation state", cmd_pi },

    { "profiling", "output all stopwatch results", cmd_profiling },
    { "profiling_reset", "reset all stopwatch results", cmd_profiling_reset },
};

const uint api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);

void api_handle(const command_t *command) 
{
    //1. обработать truncated
    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    }

    //2. отдельно обработать help
    if (strcmp(command->name, "help") == 0)
    {
        printf("%-16s %s\n", "help", "list of commands");
        for (uint32_t i = 0; i < api_command_count; i++)
        {
            printf("%-16s %s\n", api_commands[i].name, api_commands[i].help);
        }
        return;
    }

    //3
    for (uint32_t i = 0; i < api_command_count; i++)
    {
        if (strcmp(command->name, api_commands[i].name) == 0)
        {
            api_commands[i].callback(command);
            return;
        }
    }

    printf("error: unknown command '%s', try help\n", command->name);
}