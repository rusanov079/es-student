#pragma once

#include <stdint.h>

// сведения о плате и кристалле: модуль их добывает и возвращает, но не печатает
typedef struct
{
    const char *board;    // тип платы, с которым собрана прошивка
    char serial[17];      // серийный номер: 16 шестнадцатеричных цифр и '\0'
    uint32_t chip_manufacturer;
    uint32_t chip_part;
    uint32_t chip_revision;
    const char *pico_sdk; // версия Pico SDK
} device_info_t;

void device_get_info(device_info_t *info);
