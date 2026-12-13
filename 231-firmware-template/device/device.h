#pragma once

#include <stdint.h>

#define DEVICE_NAME "es-cmd-firmware-template"
#define FIRMWARE_VERSION "1.1.0"

#define DEVICE_PROJECT "231-firmware-template"
#define DEVICE_REPO "https://github.com/rusanov079/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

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
