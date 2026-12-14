#include "device/device.h"

#include <stddef.h>
#include <stdio.h>

#include "pico/version.h"
#include "pico/unique_id.h"

#include "hardware/regs/addressmap.h"
#include "hardware/regs/sysinfo.h"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

void device_get_info(device_info_t *info)
{
    //тип платы
    info->board = DEVICE_BOARD;
    //серийный номер
    pico_get_unique_board_id_string(info->board_id, sizeof(info->board_id));
    //производитель
    volatile uint32_t *chip_id = (uint32_t *)(SYSINFO_BASE + SYSINFO_CHIP_ID_OFFSET);
    uint32_t id = *chip_id;
    info->manufacturer = (id & SYSINFO_CHIP_ID_MANUFACTURER_BITS) >> SYSINFO_CHIP_ID_MANUFACTURER_LSB;
    //изделие
    info->part = (id & SYSINFO_CHIP_ID_PART_BITS) >> SYSINFO_CHIP_ID_PART_LSB;
    //ревизия кристалла
    info->revision = (id & SYSINFO_CHIP_ID_REVISION_BITS) >> SYSINFO_CHIP_ID_REVISION_LSB;
    //версия SDk
    info->sdk_version = PICO_SDK_VERSION_STRING;    
}