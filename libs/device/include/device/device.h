#pragma once

#include <stdint.h>

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

typedef struct {
    //тип платы
    const char *board;
    //серийный номер
    char board_id[17];
    //производитель
    uint32_t manufacturer;
    //изделие
    uint32_t part;
    //ревизия кристалла
    uint32_t revision;
    //версия SDk
    const char *sdk_version;
} device_info_t;

void device_get_info(device_info_t *info);