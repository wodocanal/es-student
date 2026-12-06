#pragma once
#include <stdint.h>
typedef struct {
    const char *board, *sdk;
    char serial[17];
    uint32_t manufacturer, part, revision;
} device_info_t;
void device_get_info(device_info_t *info);




