#pragma once
#define DEVICE_NAME "es-instrument"
#define FIRMWARE_VERSION "1.0.0"

#define DEVICE_PROJECT "231-firmware-template"
#define DEVICE_REPO "https://github.com/wodocanal/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif
#include <stdint.h>
typedef struct {
    const char *board, *sdk;
    char serial[17];
    uint32_t manufacturer, part, revision;
} device_info_t;
void device_get_info(device_info_t *info);



