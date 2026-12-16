#pragma once

#include <stdbool.h>

// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void);

void platform_led_set(bool on);

// использование перечисления позволяет защитить от некорректных номеров передаваемых в функцию
typedef enum {
    BUTTON_GP15,
    BUTTON_GP14,
} platform_button_t;

#define PLATFORM_BUTTON_COUNT 2

// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(platform_button_t button);