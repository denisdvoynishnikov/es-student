#include "platform/platform.h"

#include "pico/stdlib.h"
#include "logging/log.h"

#define BUTTON_GP15_PIN  15
#define BUTTON_GP14_PIN  14

#define LED_PIN PICO_DEFAULT_LED_PIN

static const int button_pins[] = {BUTTON_GP15_PIN, BUTTON_GP14_PIN};

// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void)
{
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, false);

    for (int i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        gpio_init(button_pins[i]);
        gpio_set_dir(button_pins[i], GPIO_IN);
        gpio_pull_up(button_pins[i]);
    }
}

void platform_led_set(bool on)
{
    gpio_put(LED_PIN, on);
}

// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(platform_button_t button)
{
    return !gpio_get(button_pins[button]);
}